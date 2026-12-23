/*
 * EXEC.C - Lancement d'un programme, puis retour a l'editeur
 *
 * CODE reste en memoire pendant que le programme tourne. Trois facons :
 *
 *   exe_capture() : sorties standard et d'erreur dans un fichier
 *     temporaire, ajoute ensuite au panneau Sortie. L'ecran de l'editeur
 *     reste en place : pour le compilateur.
 *
 *   exe_screen() : le programme a tout l'ecran, comme sous DOS (saisies,
 *     couleurs, graphismes). CAP.ASM copie ce qu'il affiche, et on
 *     l'ajoute au panneau Sortie au retour.
 *
 *   exe_term() : l'interpreteur de commandes lui-meme, jusqu'a EXIT.
 */

#include <dir.h>
#include <dos.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "code.h"

#define CAPSZ 16384u                    /* comme dans CAP.ASM */

void cap_start(unsigned seg);
void cap_stop(void);
unsigned long cap_count(void);
void interrupt cap_int23(void);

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

int exe_capture(char *prog, char *arg, int shell)
{
    static char b[256];
    char tmp[90], *t;
    int fd, s1, s2, r, i, n;

    t = getenv("TEMP");
    if (!t || strlen(t) > 70) t = "";
    strcpy(tmp, t);
    n = strlen(tmp);
    if (n && tmp[n - 1] != '\\') strcat(tmp, "\\");
    strcat(tmp, "CODE.OUT");

    fd = open(tmp, O_CREAT | O_TRUNC | O_WRONLY | O_BINARY, S_IREAD | S_IWRITE);
    if (fd < 0) {
        out_puts(T(T_NOLAUNCH));
        out_puts(tmp);
        out_putc('\n');
        return -1;
    }
    s1 = dup(1);
    s2 = dup(2);
    dup2(fd, 1);
    dup2(fd, 2);
    close(fd);
    r = child(prog, arg, shell);
    dup2(s1, 1);
    dup2(s2, 2);
    close(s1);
    close(s2);
    scr_back();                         /* au cas ou il aurait ecrit a l'ecran */

    if (r == -1)
        why(prog);
    else {
        fd = open(tmp, O_RDONLY | O_BINARY);
        if (fd >= 0) {
            while ((n = read(fd, b, sizeof(b))) > 0)
                for (i = 0; i < n; i++) out_putc((unsigned char)b[i]);
            close(fd);
        }
        out_newline();
    }
    remove(tmp);
    return r;
}

int exe_screen(char *prog)
{
    unsigned seg, i, n;
    unsigned long tot = 0;
    unsigned char far *p;
    int r, cap, sh;

    cap = allocmem(CAPSZ >> 4, &seg) == -1;
    scr_done();
    if (cap) cap_start(seg);
    r = child(prog, (char *)0, 0);
    if (cap) {
        cap_stop();
        tot = cap_count();
    }
    if (r != -1 && tot == 0 && scr_used()) {
        /* il a ecrit sans passer par le DOS (cprintf...) : ce serait
           perdu, on laisse le temps de lire */
        while (kbd_pending()) kbd_get(&sh);
        scr_prompt(T(T_PRESSKEY));
        while (!kbd_pending()) kbd_idle();
    }
    scr_back();
    while (kbd_pending()) kbd_get(&sh);

    if (r == -1) why(prog);
    if (cap) {
        p = (unsigned char far *)MK_FP(seg, 0);
        n = tot > CAPSZ ? CAPSZ : (unsigned)tot;
        i = tot > CAPSZ ? (unsigned)tot & (CAPSZ - 1) : 0;
        for (; n > 0; n--) {
            out_putc(p[i]);
            i = (i + 1) & (CAPSZ - 1);
        }
        out_newline();
        freemem(seg);
    }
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
