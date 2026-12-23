/*
 * EXEC.C - Lancement d'un programme, puis retour a l'editeur
 *
 * CODE reste en memoire pendant que le programme tourne. Deux facons :
 *
 *   exe_window() : dans le panneau Sortie, en direct. CAP.ASM detourne
 *     l'INT 21h : ce que le programme affiche par le DOS nous arrive
 *     (con_write) au lieu d'aller a l'ecran, et ce que l'on tape s'y
 *     ajoute. Si le programme veut l'ecran pour lui (graphismes, conio),
 *     CAP.ASM le voit a ses appels au BIOS, et on le lui laisse.
 *
 *   exe_term() : l'interpreteur de commandes, de la meme maniere, dans le
 *     panneau ou sur tout l'ecran. CODE le quitte par F6, en gardant la
 *     fenetre ; le suivant reprend au meme endroit, sans se presenter.
 */

#include <dir.h>
#include <dos.h>
#include <errno.h>
#include <process.h>
#include <stdlib.h>
#include <string.h>
#include "code.h"

#define STKSZ 2048

void cap_start(char *stk, int full, int term);
int  cap_stop(void);
void interrupt cap_int23(void);

static char stk[STKSZ];                 /* pile de con_write et con_event */
static int win;                         /* le panneau est a l'ecran */
static unsigned long shown;             /* octets affiches en plein ecran */
static int crow, crows;                 /* rangees occupees */
static int zoom = 0;                    /* terminal sur tout l'ecran */
static int canzoom;                     /* la memoire pour basculer est la */
static int boot;                        /* le shell n'a pas encore demande de
                                           commande : on n'en garde que la
                                           ligne en cours, son invite */
static char bline[OUTW];
static int bn;
static int mute;                        /* quitte par F6 ou Ctrl+J */
static int hide;                        /* ...par Ctrl+J */
static char typed[OUTW];                /* commande en cours de frappe */
static int tcur;                        /* ...et colonne du curseur */
static int err;                         /* errno du dernier lancement */
static int old_disk;
static char old_dir[70];                /* "X:\CHEMIN" du lecteur de travail */

/* Va dans le repertoire dir (complet) ; rend 0 s'il est inaccessible */
int exe_enter(char *dir)
{
    int d = dir[0] - 'A';

    old_disk = getdisk();
    old_dir[0] = dir[0];
    old_dir[1] = ':';
    old_dir[2] = '\\';
    old_dir[3] = 0;
    getcurdir(d + 1, old_dir + 3);
    if (chdir(dir) != 0) return 0;
    setdisk(d);
    return 1;
}

/* Revient au repertoire et au lecteur d'avant exe_enter() */
void exe_leave(void)
{
    chdir(old_dir);
    setdisk(old_disk);
}

/*
 * Lance prog avec un argument (ou 0) ; shell : par COMMAND.COM, pour un
 * fichier .BAT. Rend le code de retour, ou -1 (voir err).
 *
 * Ctrl+C doit arreter le programme et non CODE : il herite de nos
 * interruptions, on remplace donc INT 23h le temps de l'execution.
 */
static int child(char *prog, char *arg, int shell)
{
    void interrupt (*old23)();
    char *cs;
    int r;

    old23 = getvect(0x23);
    setvect(0x23, cap_int23);
    setcbrk(1);
    if (shell) {
        cs = getenv("COMSPEC");
        if (!cs) cs = "COMMAND.COM";
        r = spawnlp(P_WAIT, cs, cs, "/C", prog, arg, (char *)0);
    } else
        r = spawnlp(P_WAIT, prog, prog, arg, (char *)0);
    err = errno;
    setcbrk(0);
    setvect(0x23, old23);
    buf_remap();                        /* il a pu se servir de l'EMS */
    return r;
}

/* Explique dans le panneau pourquoi prog n'a pas pu etre lance */
static void why(char *prog)
{
    out_puts(err == ENOENT ? T(T_NOPROG) :
             err == ENOMEM ? T(T_NORAM) : T(T_NOLAUNCH));
    out_puts(prog);
    out_putc('\n');
}

/* Une sequence d'ANSI.SYS (ESC [ ... lettre) est en cours ; seul
   l'effacement (J) a un effet, le reste est ignore. Rend 1 si c fait
   partie d'une sequence. */
static int ansi(int c)
{
    static int st = 0;

    if (c == 0x1B) {
        st = 1;
        return 1;
    }
    if (st == 0) return 0;
    if (st == 1) st = c == '[' ? 2 : 0;
    else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
        st = 0;
        if (c == 'J') out_clear();
    }
    return 1;
}

/*
 * Appelee par CAP.ASM, pendant que le programme tourne, avec ce qu'il
 * affiche ou ce qu'il vient de lire. Interdit ici : le DOS. force : le DOS
 * a lui-meme ecrit a l'ecran (echo de la saisie), on redessine tout ;
 * force = 2 : c'est une commande tapee dans le shell.
 */
void con_write(char far *p, unsigned n, int force)
{
    int c;

    if (mute) return;
    if (!win) shown += n;
    if (force == 2 && n == 1 && win) {  /* ligne vide, ou macro de DOSKEY,
                                           que l'on ne voit qu'a l'ecran */
        scr_read(out_row, out_col, typed);
        out_puts(typed);
    }
    while (n--) {
        c = (unsigned char)*p++;
        if (ansi(c)) continue;
        if (!boot) out_putc(c);
        else if (c == '\n') bn = 0;
        else if (c >= ' ' && bn < SCOLS) bline[bn++] = (char)c;
    }
    if (win && !boot) out_live(crow, crows, force);
}

/* Rangees du panneau, ou de tout l'ecran */
static void place(int full)
{
    crow = full ? 0 : SROW - PROWS;
    crows = full ? SROWS : PROWS;
}

/* Le programme n'a ecrit que sans passer par le DOS (cprintf...) : ce
   serait perdu, on laisse le temps de lire */
static void look(void)
{
    int sh;

    if (shown || !scr_used()) return;
    while (kbd_pending()) kbd_get(&sh);
    scr_prompt(T(T_PRESSKEY));
    while (!kbd_pending()) kbd_idle();
    while (kbd_pending()) kbd_get(&sh);
}

/* Evenements signales par CAP.ASM (memes numeros) */
#define EV_FULL   1                     /* un programme prend tout l'ecran */
#define EV_PROMPT 2                     /* le shell va lire une commande */
#define EV_CLS    3                     /* CLS */
#define EV_ZOOM   4                     /* Alt+Entree */
#define EV_UP     5                     /* Maj+PgPrec */
#define EV_DOWN   6                     /* Maj+PgSuiv */
#define EV_LIVE   7                     /* autre touche ensuite */
#define EV_BREAK  8                     /* Ctrl+C pendant la frappe */
#define EV_EXIT   9                     /* F6 */
#define EV_LOST   10                    /* saisie abandonnee, sans prevenir */
#define EV_BACK   11                    /* fin du programme en plein ecran */
#define EV_HIDE   12                    /* Ctrl+J */

void con_event(int ev)
{
    if (mute) return;
    if (out_off == 0 && (ev == EV_ZOOM || ev == EV_UP || ev == EV_DOWN ||
                         ev == EV_BREAK))
        tcur = scr_read(out_row, out_col, typed);

    switch (ev) {
    case EV_FULL:
        win = 0;
        shown = 0;
        scr_blank();
        return;
    case EV_PROMPT:
        if (boot) {
            boot = 0;
            bline[bn] = 0;
            if (out_left) out_unline();
            else out_newline();
            out_left = 0;
            out_puts(bline);
        }
        out_off = 0;
        break;
    case EV_BACK:
        look();
        scr_mode();
        win = 1;
        break;
    case EV_CLS:
        out_clear();
        break;
    case EV_ZOOM:
        if (canzoom) {
            scr_image(zoom);
            zoom = !zoom;
        }
        place(zoom);
        /* on revient aussi en bas */
    case EV_LIVE:
        out_off = 0;
        out_live(crow, crows, 1);
        scr_type(out_row, out_col, typed, tcur);
        return;
    case EV_UP:
        out_off += crows - 1;
        break;
    case EV_DOWN:
        out_off -= crows - 1;
        if (out_off <= 0) {
            con_event(EV_LIVE);
            return;
        }
        break;
    case EV_BREAK:
        out_off = 0;
        out_puts(typed);
        out_puts("^C\n");
        break;
    case EV_LOST:
        out_putc('\n');
        break;
    case EV_HIDE:
        hide = 1;
    case EV_EXIT:
        out_off = 0;
        mute = 1;
        return;
    }
    out_live(crow, crows, 1);
    if (ev == EV_UP && out_off == 0)    /* rien a remonter */
        scr_type(out_row, out_col, typed, tcur);
}

/*
 * Lance prog dans le panneau, qui doit etre ouvert et affiche. full : il
 * peut prendre tout l'ecran. Rend son code de retour, ou -1.
 */
int exe_window(char *prog, char *arg, int shell, int full)
{
    int r, sh;

    win = 1;
    boot = mute = 0;
    place(0);
    scr_shape(1);
    out_live(crow, crows, 1);
    cap_start(stk + STKSZ, full, 0);
    r = child(prog, arg, shell);
    if ((cap_stop() & 1) && r != -1) look();
    scr_back();
    while (kbd_pending()) kbd_get(&sh);
    out_newline();
    if (r == -1) why(prog);
    return r;
}

/* L'interpreteur integre a DOSBox n'appelle pas les interruptions que
   CAP.ASM surveille */
static int dosbox(char *cs)
{
    return cs[0] == 'Z' &&
           *(unsigned long far *)MK_FP(0xF000, 0xE061) == 0x42534F44L;
}

/*
 * Terminal : COMMAND.COM, ou celui de COMSPEC, dans le panneau (ouvert et
 * affiche). Rend 0 apres EXIT, 1 si on l'a quitte par F6, 2 par
 * Ctrl+J, -1 en cas d'echec.
 */
int exe_term(void)
{
    char *cs = getenv("COMSPEC");
    int r, sh, k = 0;

    if (!cs) cs = "COMMAND.COM";
    if (dosbox(cs)) {                   /* directement sur tout l'ecran */
        scr_done();
        scr_term(1);
        r = child(cs, (char *)0, 0);
        scr_term(0);
    } else {
        win = boot = 1;
        bn = mute = hide = out_off = 0;
        canzoom = scr_image(0);         /* reserve : con_event ne peut pas
                                           le demander au DOS */
        if (!canzoom) zoom = 0;
        place(zoom);
        scr_shape(1);
        out_live(crow, crows, 1);
        cap_start(stk + STKSZ, 1, 1);
        r = child(cs, (char *)0, 0);
        k = cap_stop();
    }
    scr_back();
    while (kbd_pending()) kbd_get(&sh);
    if (r == -1) {
        out_newline();
        why(cs);
        return -1;
    }
    out_left = (k & 2) != 0;
    return !out_left ? 0 : hide ? 2 : 1;
}

/* Repertoire courant, complet, dans buf (70 octets) */
void exe_where(char *buf)
{
    buf[0] = (char)('A' + getdisk());
    strcpy(buf + 1, ":\\");
    getcurdir(0, buf + 3);
}
