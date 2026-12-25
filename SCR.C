/*
 * SCR.C - Ecran en ecriture directe dans la memoire video
 *
 * On compose l'image dans scr_sh (copie de travail en memoire
 * proche), puis scr_flush() n'ecrit en memoire video que les
 * cellules qui ont change depuis la derniere fois (scr_on).
 * Le BIOS (INT 10h) ne sert qu'a lire le mode et a placer ou
 * dessiner le curseur.
 */

#include <dos.h>
#include <string.h>
#include "code.h"

cell_t scr_sh[SCOLS * MAXROWS];         /* image en preparation */
int scr_h = 25;                         /* rangees de l'ecran */

static cell_t far *scr_on = 0;          /* image deja a l'ecran (bloc DOS) */
static cell_t far *vram;
static int cur_r = -1, cur_c = -1, cur_ins = -1;
static unsigned orig_shape;

static void bios(unsigned ax, unsigned bx)
{
    union REGS r;

    r.x.ax = ax;
    r.x.bx = bx;
    int86(0x10, &r, &r);
}

/* Une carte VGA en couleurs ? Sans elle, 25 lignes seulement */
int scr_vga(void)
{
    static int vga = -1;
    union REGS r;

    if (vga < 0) {
        r.x.ax = 0x1A00;
        int86(0x10, &r, &r);
        vga = r.h.al == 0x1A && r.h.bl == 8;
    }
    return vga;
}

static void crtc(int reg, int v)
{
    outportb(0x3D4, reg);
    outportb(0x3D5, v);
}

/*
 * Passe a une image de 480 points, comme le mode graphique 640x480, au lieu
 * des 400 du mode texte : n rangees de h points. Le BIOS ne sait pas le
 * faire, on regle la carte VGA.
 */
static void points480(int n, int h)
{
    int e = n * h - 1;                  /* derniere ligne de points */

    disable();
    crtc(0x11, 0x0C);                   /* deverrouille les registres 0 a 7 */
    crtc(0x06, 0x0B);                   /* 525 lignes en tout */
    crtc(0x10, 0xEA);                   /* synchronisation */
    crtc(0x15, 0xE7);                   /* extinction : debut, fin */
    crtc(0x16, 0x04);
    crtc(0x07, 0x3C | ((e >> 7) & 0x02) | ((e >> 3) & 0x40));
    crtc(0x12, e & 0xFF);               /* fin de l'image */
    outportb(0x3C2, (inportb(0x3CC) & 0x0D) | 0xE2);
    enable();
}

/*
 * Met le mode texte 80 x n, ecran efface. DISPLAY.SYS fournit alors les
 * polices de la page de codes active.
 *   25 : 9x16, 400 points    28 : 9x14, 400 points    50 : 9x8, 400 points
 *   30 : 9x16, 480 points    34 : 9x14, 480 points
 */
static void text(int n)
{
    union REGS r;

    if (scr_vga()) bios(0x1202, 0x30);          /* 400 points */
    bios(0x0003, 0);
    if (n == 28 || n == 34) bios(0x1111, 0);
    if (n == 50) bios(0x1112, 0);
    if (n == 30) points480(30, 16);
    if (n == 34) points480(34, 14);
    if (n != 25) {                      /* le BIOS doit le savoir */
        *(unsigned char far *)MK_FP(0x40, 0x84) = (unsigned char)(n - 1);
        *(unsigned short far *)MK_FP(0x40, 0x4C) = n * SCOLS * 2;
    }
    r.h.ah = 0x03;
    r.h.bh = 0;
    int86(0x10, &r, &r);
    orig_shape = r.x.cx;
}

/*
 * Mode texte de scr_h rangees. Si l'ecran n'y est pas deja (40 colonnes,
 * autre hauteur, graphique), change de mode.
 */
void scr_mode(void)
{
    union REGS r;
    unsigned off, rows;
    int mode;

    r.h.ah = 0x0F;
    int86(0x10, &r, &r);
    mode = r.h.al & 0x7F;
    if (mode == 7 || !scr_vga()) scr_h = 25;
    rows = *(unsigned char far *)MK_FP(0x40, 0x84);   /* 0 avant l'EGA */
    if (mode != 7 && ((mode != 3 && mode != 2) || r.h.ah != SCOLS ||
                      (rows != 0 && rows != (unsigned)SROWS - 1))) {
        text(SROWS);
        mode = 3;
    }
    off = *(unsigned short far *)MK_FP(0x40, 0x4E);   /* page active */
    vram = (cell_t far *)MK_FP(mode == 7 ? 0xB000 : 0xB800, off);

    if (orig_shape == 0) {
        r.h.ah = 0x03;
        r.h.bh = 0;
        int86(0x10, &r, &r);
        orig_shape = r.x.cx;
        if (orig_shape & 0x2000)        /* curseur cache au lancement */
            orig_shape = (mode == 7) ? 0x0B0C : 0x0607;
    }
}

/* Rend 0 si la memoire manque */
int scr_init(void)
{
    unsigned seg;
    int i;

    if (!scr_on) {
        if (allocmem(SCOLS * MAXROWS / 8, &seg) != -1) return 0;
        scr_on = (cell_t far *)MK_FP(seg, 0);
    }
    scr_mode();
    for (i = 0; i < SCOLS * SROWS; i++) {
        scr_sh[i] = (A_TEXT << 8) | ' ';
        scr_on[i] = 0;                  /* force le premier affichage */
    }
    return 1;
}

/* Change le nombre de rangees ; il faut ensuite tout recomposer */
void scr_lines(int n)
{
    scr_h = n;
    scr_back();
}

/* Affiche h rangees ; force : meme ce qui n'a pas change, quelqu'un
   d'autre ayant pu ecrire a l'ecran */
void scr_rows(int row, int h, int force)
{
    register unsigned i;
    unsigned n = h * SCOLS, k = row * SCOLS;
    cell_t *s = scr_sh + k;
    cell_t far *o = scr_on + k;
    cell_t far *v = vram + k;

    for (i = 0; i < n; i++)
        if (s[i] != o[i] || force) {
            o[i] = s[i];
            v[i] = s[i];
        }
    if (force) cur_r = -1;              /* le curseur a pu bouger aussi */
}

void scr_flush(void)
{
    scr_rows(0, SROWS, 0);
}

/* Reprend l'ecran apres l'execution d'un programme, quoi qu'il ait fait
   du mode video, et prepare un affichage complet */
void scr_back(void)
{
    scr_init();
    cur_r = cur_c = cur_ins = -1;
}

/* Cellules de l'ecran qu'un programme a laisse */
static int cells(void)
{
    int rows = *(unsigned char far *)MK_FP(0x40, 0x84);

    return SCOLS * (rows ? rows + 1 : 25);
}

/* Y a-t-il quelque chose d'ecrit sur l'ecran (en mode texte) ? */
int scr_used(void)
{
    union REGS r;
    int i, m;

    r.h.ah = 0x0F;
    int86(0x10, &r, &r);
    m = r.h.al & 0x7F;
    if (m != 2 && m != 3 && m != 7) return 0;
    for (i = cells(); --i >= 0; )
        if ((vram[i] & 0xFF) != ' ' && (vram[i] & 0xFF) != 0) return 1;
    return 0;
}

/* Un ecran de memoire DOS, reserve au premier usage et jamais rendu ; 0 si
   la memoire manque */
static cell_t far *spare(void)
{
    static unsigned seg = 0;
    unsigned u;

    if (!seg) {
        if (allocmem(SCOLS * MAXROWS / 8, &u) != -1) return 0;
        seg = u;
    }
    return (cell_t far *)MK_FP(seg, 0);
}

/* Met de cote l'image de travail (in = 0) ou la reprend (in = 1) ; rend 0
   si la memoire manque */
int scr_image(int in)
{
    cell_t far *t = spare();
    int i;

    if (!t) return 0;
    for (i = 0; i < SCOLS * SROWS; i++)
        if (in) scr_sh[i] = t[i];
        else t[i] = scr_sh[i];
    return 1;
}

/* Un programme prend l'ecran : lui donne 25 lignes, vides. scr_sh ne change
   pas. Au retour, scr_mode, puis tout redessiner (scr_rows, force). */
void scr_blank(void)
{
    int i;

    if (SROWS != 25) text(25);
    for (i = 0; i < SCOLS * 25; i++) vram[i] = 0x0720;
    cur_r = cur_ins = -1;
    scr_cursor(0, 0);
    scr_shape(1);
}

/* Ce qui est vraiment affiche en rangee row a partir de col, sans les
   blancs de la fin ; rend la colonne du curseur */
int scr_read(int row, int col, char *buf)
{
    union REGS r;
    cell_t far *v = vram + row * SCOLS;
    int n = 0, k = 0;

    for (; col < SCOLS; col++) {
        buf[n++] = (char)(v[col] & 0xFF);
        if (buf[n - 1] != ' ' && buf[n - 1]) k = n;
    }
    buf[k] = 0;
    r.h.ah = 0x03;
    r.h.bh = 0;
    int86(0x10, &r, &r);
    return r.h.dl;
}

/* L'inverse : ecrit s a l'ecran sans passer par scr_sh, curseur en cur */
void scr_type(int row, int col, char *s, int cur)
{
    cell_t far *v = vram + row * SCOLS + col;

    while (*s) *v++ = (cell_t)(0x0700 | (unsigned char)*s++);
    scr_cursor(row, cur);
}

/*
 * Ecran du terminal, quand il est confie au DOS (EXEC.C, exe_dosbox) : le
 * garde (in = 0) ou le remet (in = 1), curseur compris. On ne garde qu'un
 * ecran 80x25 en mode texte. Sans memoire, le terminal repart d'un ecran
 * vide.
 */
void scr_term(int in)
{
    static int kept = 0, row, col;
    union REGS r;
    cell_t far *t = spare();
    cell_t far *v = vram;
    int i, m;

    if (!t) return;
    if (in) {
        if (!kept) return;
        for (i = 0; i < SCOLS * 25; i++) v[i] = t[i];
        scr_cursor(row, col);
        return;
    }
    kept = 0;
    r.h.ah = 0x0F;
    int86(0x10, &r, &r);
    m = r.h.al & 0x7F;
    i = *(unsigned char far *)MK_FP(0x40, 0x84);
    if ((m != 2 && m != 3 && m != 7) || r.h.ah != SCOLS ||
        (i != 0 && i != 24)) return;
    v = (cell_t far *)MK_FP(m == 7 ? 0xB000 : 0xB800,
                            *(unsigned short far *)MK_FP(0x40, 0x4E));
    for (i = 0; i < SCOLS * 25; i++) t[i] = v[i];
    r.h.ah = 0x03;                      /* BH : page active, vu plus haut */
    int86(0x10, &r, &r);
    row = r.h.dh;
    col = r.h.dl;
    kept = 1;
}

/* Message en bas a droite, sans toucher au reste de l'ecran */
void scr_prompt(char *s)
{
    cell_t far *v = vram + cells() - strlen(s);

    while (*s) *v++ = (cell_t)((A_TITLE << 8) | (unsigned char)*s++);
}

/* row = SROWS : curseur cache (hors de l'ecran) */
void scr_cursor(int row, int col)
{
    union REGS r;

    if (row == cur_r && col == cur_c)
        return;
    cur_r = row;
    cur_c = col;
    r.h.ah = 0x02;
    r.h.bh = 0;
    r.h.dh = (unsigned char)row;
    r.h.dl = (unsigned char)col;
    int86(0x10, &r, &r);
}

/* Insertion : forme d'origine (souligne) ; remplacement : pave */
void scr_shape(int insert)
{
    union REGS r;

    if (insert == cur_ins)
        return;
    cur_ins = insert;
    r.h.ah = 0x01;
    r.x.cx = insert ? orig_shape : (orig_shape & 0x00FF);
    int86(0x10, &r, &r);
}

void scr_puts(int row, int col, char *s, int attr)
{
    cell_t *d = scr_sh + row * SCOLS + col;

    if (col < 0) return;                /* boite trop large */
    while (*s && col < SCOLS) {
        *d++ = (cell_t)((attr << 8) | (unsigned char)*s++);
        col++;
    }
}

void scr_fill(int row, int col, int n, int ch, int attr)
{
    cell_t *d = scr_sh + row * SCOLS + col;
    cell_t v = (cell_t)((attr << 8) | (unsigned char)ch);

    if (col < 0) return;                /* boite trop large */
    while (n-- > 0 && col++ < SCOLS)
        *d++ = v;
}

/* Change l'attribut de n cellules sans toucher aux caracteres */
void scr_attr(int row, int col, int n, int attr)
{
    cell_t *d = scr_sh + row * SCOLS + col;

    while (n-- > 0 && col++ < SCOLS) {
        *d = (cell_t)((*d & 0x00FF) | ((cell_t)attr << 8));
        d++;
    }
}

/* Ombre facon EDIT d'un rectangle : deux colonnes a droite, une rangee
   en dessous, decalees d'une rangee et de deux colonnes */
void scr_shadow(int r0, int c0, int h, int w)
{
    int r;

    for (r = r0 + 1; r <= r0 + h && r < SROWS; r++)
        scr_attr(r, c0 + w, 2, A_DSHAD);
    if (r0 + h < SROWS)
        scr_attr(r0 + h, c0 + 2, w, A_DSHAD);
}

/* Rectangle encadre d'un trait simple, interieur vide */
void scr_box(int r0, int c0, int h, int w, int attr)
{
    int r;

    for (r = r0; r < r0 + h; r++)
        scr_fill(r, c0, w, ' ', attr);
    scr_fill(r0, c0, w, 0xC4, attr);
    scr_fill(r0 + h - 1, c0, w, 0xC4, attr);
    for (r = r0 + 1; r < r0 + h - 1; r++) {
        scr_fill(r, c0, 1, 0xB3, attr);
        scr_fill(r, c0 + w - 1, 1, 0xB3, attr);
    }
    scr_fill(r0, c0, 1, 0xDA, attr);
    scr_fill(r0, c0 + w - 1, 1, 0xBF, attr);
    scr_fill(r0 + h - 1, c0, 1, 0xC0, attr);
    scr_fill(r0 + h - 1, c0 + w - 1, 1, 0xD9, attr);
}

/*
 * Libelle avec lettre d'acces : le caractere qui suit '&' est la
 * lettre d'acces, dessinee avec l'attribut hot (0 : comme le reste).
 * S'arrete a la tabulation qui precede la touche, dans les menus.
 */
void scr_hot(int row, int col, char *s, int attr, int hot)
{
    cell_t *d = scr_sh + row * SCOLS + col;
    int a;

    if (col < 0) return;                /* boite trop large */
    while (*s && *s != '\t' && col < SCOLS) {
        a = attr;
        if (*s == '&' && s[1]) {
            s++;
            if (hot) a = hot;
        }
        *d++ = (cell_t)((a << 8) | (unsigned char)*s++);
        col++;
    }
}

void scr_done(void)
{
    union REGS r;
    int i;

    if (SROWS != 25)
        text(25);                       /* ecran DOS normal */
    else {
        for (i = 0; i < SROWS; i++)
            scr_fill(i, 0, SCOLS, ' ', 0x07);
        scr_flush();
    }
    cur_r = -1;
    scr_cursor(0, 0);
    r.h.ah = 0x01;
    r.x.cx = orig_shape;
    int86(0x10, &r, &r);
}
