/*
 * KEYS.C - KEYS.EXE : quelles touches arrivent jusqu'au DOS ?
 *
 * Une machine virtuelle, un emulateur ou le systeme hote peuvent garder
 * certaines combinaisons pour eux. Ce programme montre ce que le BIOS
 * recoit et coche les raccourcis de la liste au fur et a mesure.
 */

#include <conio.h>
#include <dos.h>
#include <stdio.h>
#include <string.h>
#include "msc.h"

#define SHIFT 1
#define NOSH  0
#define ANY   2

struct key {
    char *name;
    int scan;                       /* code etendu, ou 0 : voir asc */
    int asc;
    int shift;
    char *use;
};

static struct key keys[] = {
    { "Alt+Haut",         0x98, 0,    NOSH,  "deplacer la ligne (CODE 0.3.0)" },
    { "Alt+Bas",          0xA0, 0,    NOSH,  "deplacer la ligne" },
    { "Alt+Maj+Haut",     0x98, 0,    SHIFT, "dupliquer la ligne" },
    { "Alt+Maj+Bas",      0xA0, 0,    SHIFT, "dupliquer la ligne" },
    { "Ctrl+Maj+K",       0,    11,   SHIFT, "supprimer la ligne" },
    { "Ctrl+Maj+S",       0,    19,   SHIFT, "enregistrer sous" },
    { "Ctrl+Maj+Z",       0,    26,   SHIFT, "refaire" },
    { "F9",               0x43, 0,    ANY,   "compiler" },
    { "Ctrl+F9",          0x66, 0,    ANY,   "executer" },
    { "F8",               0x42, 0,    ANY,   "erreur suivante" },
    { "Maj+F8",           0x5B, 0,    ANY,   "erreur precedente" },
    { "Maj+Tab",          0x0F, 0,    ANY,   "desindenter" },
    { "Ctrl+Tab",         0x94, 0,    ANY,   "a l'etude" },
    { "Alt+Tab",          0xA5, 0,    ANY,   "a l'etude" }
};

#define NKEYS ((int)(sizeof(keys) / sizeof(keys[0])))
#define ROW1  5

/* Curseur, 1 : la premiere colonne ou ligne */
static void gotoxy(int col, int row)
{
    union REGS r;

    r.h.ah = 2;
    r.h.bh = 0;
    r.h.dh = (unsigned char)(row - 1);
    r.h.dl = (unsigned char)(col - 1);
    int86(0x10, &r, &r);
}

/* Efface l'ecran, en remettant le mode texte */
static void clrscr(void)
{
    union REGS r;

    r.x.ax = 3;
    int86(0x10, &r, &r);
}

int main(void)
{
    union REGS r;
    int enh, i, asc, scan, sh, hit, esc = 0, got = 0;
    char done[NKEYS];

    memset(done, 0, sizeof(done));
    enh = (*(unsigned char far *)MK_FP(0x40, 0x96) & 0x10) != 0;
    clrscr();
    printf("KEYS - essayez chaque combinaison ; Echap deux fois pour quitter.\n");
    printf("Clavier %s\n\n", enh ? "etendu (101/102 touches)" :
           "ancien (83/84 touches) : Alt+fleches impossible");
    printf("  Recu ?  Touche            Usage\n");
    for (i = 0; i < NKEYS; i++) {
        gotoxy(1, ROW1 + i);
        printf("   [ ]    %-16s  %s", keys[i].name, keys[i].use);
    }
    while (esc < 2) {
        gotoxy(1, ROW1 + NKEYS + 1);
        printf("%d / %d recues", got, NKEYS);
        gotoxy(1, ROW1 + NKEYS + 3);
        r.h.ah = (unsigned char)(enh ? 0x10 : 0);
        int86(0x16, &r, &r);
        asc = r.h.al;
        scan = r.h.ah;
        r.h.ah = 2;
        int86(0x16, &r, &r);
        sh = (r.h.al & 3) != 0;
        esc = asc == 27 ? esc + 1 : 0;
        printf("Derniere touche : ASCII %3d, code %02Xh, Maj %s   ",
               asc, scan, sh ? "oui" : "non");

        hit = -1;
        for (i = 0; i < NKEYS; i++) {
            if (keys[i].shift != ANY && keys[i].shift != sh) continue;
            if (keys[i].scan ? (scan == keys[i].scan && (asc == 0 || asc == 0xE0))
                             : asc == keys[i].asc)
                hit = i;
        }
        if (hit >= 0 && !done[hit]) {
            done[hit] = 1;
            got++;
            gotoxy(5, ROW1 + hit);
            putch('X');
        }
    }
    clrscr();
    printf("%d touches recues sur %d.\n", got, NKEYS);
    for (i = 0; i < NKEYS; i++)
        if (!done[i]) printf("  non recue : %s\n", keys[i].name);
    return 0;
}
