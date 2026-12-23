/*
 * EXEC.C - Lancement d'un programme, puis retour a l'editeur
 *
 * CODE reste en memoire pendant que le programme tourne. Deux facons :
 *
 *   exe_window() : dans le panneau Sortie, en direct. CAP.ASM detourne
 *     l'INT 21h : ce que le programme affiche par le DOS nous arrive
 *     (con_write) au lieu d'aller a l'ecran, et ce que l'on tape s'y
 *     ajoute. Si le programme veut l'ecran pour lui (graphismes, conio),
 *     CAP.ASM le voit a ses appels au BIOS, et on le lui laisse
 *     (con_full).
 *
 *   exe_term() : l'interpreteur de commandes lui-meme, jusqu'a EXIT.
 */

#include <dir.h>
#include <dos.h>
#include <errno.h>
#include <process.h>
#include <stdlib.h>
#include <string.h>
#include "code.h"

#define STKSZ 2048

void cap_start(char *stk, int full);
int  cap_stop(void);
void interrupt cap_int23(void);

static char stk[STKSZ];                 /* pile de con_write et con_full */
static int win;                         /* le panneau est a l'ecran */
static unsigned long shown;             /* octets affiches en plein ecran */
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

/*
 * Appelee par CAP.ASM, pendant que le programme tourne, avec ce qu'il
 * affiche ou ce qu'il vient de lire. Interdit ici : le DOS. force : le DOS
 * a lui-meme ecrit a l'ecran (echo de la saisie), on redessine tout.
 */
void con_write(char far *p, unsigned n, int force)
{
    if (!win) shown += n;
    while (n--) out_putc((unsigned char)*p++);
    if (win) out_live(SROW - PROWS, PROWS, force);
}

/* Appelee par CAP.ASM : le programme prend tout l'ecran */
void con_full(void)
{
    win = 0;
    scr_done();
}

/*
 * Lance prog dans le panneau, qui doit etre ouvert et affiche. full : il
 * peut prendre tout l'ecran. Rend son code de retour, ou -1.
 */
int exe_window(char *prog, char *arg, int shell, int full)
{
    int r, sh;

    win = 1;
    shown = 0;
    scr_shape(1);
    out_live(SROW - PROWS, PROWS, 1);
    cap_start(stk + STKSZ, full);
    r = child(prog, arg, shell);
    full = cap_stop();
    win = 0;
    if (full && r != -1 && shown == 0 && scr_used()) {
        /* il a ecrit sans passer par le DOS (cprintf...) : ce serait
           perdu, on laisse le temps de lire */
        while (kbd_pending()) kbd_get(&sh);
        scr_prompt(T(T_PRESSKEY));
        while (!kbd_pending()) kbd_idle();
    }
    scr_back();
    while (kbd_pending()) kbd_get(&sh);
    out_newline();
    if (r == -1) why(prog);
    return r;
}

/* Terminal : COMMAND.COM (ou celui de COMSPEC) sur tout l'ecran, que l'on
   retrouve comme on l'avait laisse. Rien n'est copie dans le panneau, sauf
   l'explication d'un echec (rend alors -1). */
int exe_term(void)
{
    char *cs = getenv("COMSPEC");
    int r, sh;

    if (!cs) cs = "COMMAND.COM";
    scr_done();
    scr_term(1);
    r = child(cs, (char *)0, 0);
    scr_term(0);
    scr_back();
    while (kbd_pending()) kbd_get(&sh);
    if (r == -1 && out_open()) {
        out_clear();
        why(cs);
    }
    return r;
}
