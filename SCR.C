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

cell_t scr_sh[SCOLS * SROWS];           /* image en preparation */

static cell_t scr_on[SCOLS * SROWS];    /* image deja a l'ecran */
static cell_t far *vram;
static int cur_r = -1, cur_c = -1, cur_ins = -1;
static unsigned orig_shape;

/*
 * Ecran 80x25 texte uniquement. Si le mode courant n'est pas
 * 80x25 (40 colonnes, 43/50 lignes, graphique), on repasse en
 * mode 3 ; DISPLAY.SYS recharge alors la page de codes active.
 */
int scr_init(void)
{
    union REGS r;
    unsigned off, rows;
    int mode, i;

    r.h.ah = 0x0F;
    int86(0x10, &r, &r);
    mode = r.h.al & 0x7F;
    rows = *(unsigned char far *)MK_FP(0x40, 0x84);   /* 0 avant l'EGA */
    if (mode != 7 && ((mode != 3 && mode != 2) || r.h.ah != SCOLS ||
                      (rows != 0 && rows != SROWS - 1))) {
        r.x.ax = 0x0003;
        int86(0x10, &r, &r);
        mode = 3;
    }
    off = *(unsigned short far *)MK_FP(0x40, 0x4E);   /* page active */
    vram = (cell_t far *)MK_FP(mode == 7 ? 0xB000 : 0xB800, off);

    r.h.ah = 0x03;
    r.h.bh = 0;
    int86(0x10, &r, &r);
    orig_shape = r.x.cx;
    if (orig_shape & 0x2000)            /* curseur cache au lancement */
        orig_shape = (mode == 7) ? 0x0B0C : 0x0607;

    for (i = 0; i < SCOLS * SROWS; i++) {
        scr_sh[i] = (A_TEXT << 8) | ' ';
        scr_on[i] = 0;                  /* force le premier affichage */
    }
    return 1;
}

/* Affiche h rangees ; force : meme ce qui n'a pas change, quelqu'un
   d'autre ayant pu ecrire a l'ecran */
void scr_rows(int row, int h, int force)
{
    register unsigned i;
    unsigned n = h * SCOLS, k = row * SCOLS;
    cell_t *s = scr_sh + k, *o = scr_on + k;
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
    unsigned shape = orig_shape;

    scr_init();
    orig_shape = shape;
    cur_r = cur_c = cur_ins = -1;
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
    for (i = 0; i < SCOLS * SROWS; i++)
        if ((vram[i] & 0xFF) != ' ' && (vram[i] & 0xFF) != 0) return 1;
    return 0;
}

/*
 * Ecran du terminal, retrouve d'une ouverture a l'autre : le garde
 * (in = 0) ou le remet (in = 1), curseur compris. On ne garde qu'un
 * ecran 80x25 en mode texte. Sans memoire, le terminal repart d'un ecran
 * vide.
 */
void scr_term(int in)
{
    static unsigned seg = 0;            /* bloc DOS, jamais rendu */
    static int kept = 0, row, col;
    union REGS r;
    cell_t far *t;
    cell_t far *v = vram;
    unsigned u;
    int i, m;

    if (!seg) {
        if (allocmem(SCOLS * SROWS / 8, &u) != -1) return;
        seg = u;
    }
    t = (cell_t far *)MK_FP(seg, 0);
    if (in) {
        if (!kept) return;
        for (i = 0; i < SCOLS * SROWS; i++) v[i] = t[i];
        scr_cursor(row, col);
        return;
    }
    kept = 0;
    r.h.ah = 0x0F;
    int86(0x10, &r, &r);
    m = r.h.al & 0x7F;
    i = *(unsigned char far *)MK_FP(0x40, 0x84);
    if ((m != 2 && m != 3 && m != 7) || r.h.ah != SCOLS ||
        (i != 0 && i != SROWS - 1)) return;
    v = (cell_t far *)MK_FP(m == 7 ? 0xB000 : 0xB800,
                            *(unsigned short far *)MK_FP(0x40, 0x4E));
    for (i = 0; i < SCOLS * SROWS; i++) t[i] = v[i];
    r.h.ah = 0x03;                      /* BH : page active, vu plus haut */
    int86(0x10, &r, &r);
    row = r.h.dh;
    col = r.h.dl;
    kept = 1;
}

/* Message en bas a droite, sans toucher au reste de l'ecran */
void scr_prompt(char *s)
{
    cell_t far *v = vram + SCOLS * SROWS - strlen(s);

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

    for (i = 0; i < SROWS; i++)
        scr_fill(i, 0, SCOLS, ' ', 0x07);  /* ecran DOS normal */
    scr_flush();
    cur_r = -1;
    scr_cursor(0, 0);
    r.h.ah = 0x01;
    r.x.cx = orig_shape;
    int86(0x10, &r, &r);
}
