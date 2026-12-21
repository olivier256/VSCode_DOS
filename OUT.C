/*
 * OUT.C - Panneau Sortie, sous l'editeur
 *
 * Garde les lignes affichees par le compilateur ou le programme, dans un
 * bloc DOS de OUTSZ octets reserve a la premiere utilisation. Quand il
 * est plein, les plus anciennes lignes sont oubliees. Les lignes sont
 * coupees a la largeur du panneau des leur arrivee.
 */

#include <dos.h>
#include <string.h>
#include "vscode.h"

#define OUTSZ   16384u

int out_sel = 0;                    /* ligne choisie */

static unsigned oseg = 0;           /* segment du bloc, 0 : pas encore reserve */
static unsigned olen = 0;           /* octets utilises */
static int nl = 0;                  /* lignes terminees par '\n' */
static int ocol = 0;                /* colonne de la derniere ligne */
static int ocr = 0;                 /* le dernier caractere est un '\r' */
static int otop = 0;                /* premiere ligne visible */

#define OPTR(o) ((unsigned char far *)MK_FP(oseg, (o)))

/* Rend 0 si la memoire manque */
int out_open(void)
{
    unsigned s;

    if (!oseg) {
        if (allocmem(OUTSZ >> 4, &s) != -1) return 0;
        oseg = s;
    }
    return 1;
}

void out_clear(void)
{
    olen = 0;
    nl = ocol = ocr = 0;
    otop = out_sel = 0;
}

/* Nombre de lignes ; la derniere compte meme sans '\n' */
int out_count(void)
{
    return nl + (ocol > 0);
}

/* Oublie le premier quart du texte, en lignes entieres */
static void drop(void)
{
    unsigned char far *p = OPTR(0);
    unsigned i = 0, j;

    while (i < olen && (i < OUTSZ / 4 || p[i - 1] != '\n'))
        if (p[i++] == '\n') nl--;
    for (j = 0; i < olen; i++, j++)
        p[j] = p[i];
    olen = j;
}

static void put(int c)
{
    if (olen >= OUTSZ) drop();
    *OPTR(olen) = (unsigned char)c;
    olen++;
    if (c == '\n') {
        nl++;
        ocol = 0;
    } else
        ocol++;
}

void out_putc(int c)
{
    if (!oseg) return;
    if (ocr && c != '\n' && c != '\r' && ocol)
        put('\n');                  /* '\r' seul : la ligne est recommencee */
    ocr = (c == '\r');
    switch (c) {
    case '\r':
    case 0:
    case 7:
    case 0x1A:
        return;
    case '\n':
        put('\n');
        return;
    case 8:
        if (ocol) {
            ocol--;
            olen--;
        }
        return;
    case '\t':
        do
            out_putc(' ');
        while (ocol & 7);
        return;
    }
    if (ocol >= TCOLS) put('\n');
    put(c);
}

void out_puts(char *s)
{
    while (*s) out_putc((unsigned char)*s++);
}

/* Commence une ligne, si ce n'est deja fait */
void out_newline(void)
{
    if (ocol) out_putc('\n');
}

/* Debut de la ligne n */
static unsigned line_at(int n)
{
    unsigned char far *p = OPTR(0);
    unsigned i = 0;

    while (n > 0 && i < olen)
        if (p[i++] == '\n') n--;
    return i;
}

static unsigned get(unsigned i, char *buf)
{
    unsigned char far *p = OPTR(0);
    int k = 0;

    while (i < olen && p[i] != '\n') buf[k++] = (char)p[i++];
    buf[k] = 0;
    return i + 1;
}

/* Copie la ligne n dans buf (OUTW octets) */
void out_line(int n, char *buf)
{
    buf[0] = 0;
    if (oseg) get(line_at(n), buf);
}

/* Choisit la ligne n (ramenee dans les bornes) */
void out_select(int n)
{
    if (n >= out_count()) n = out_count() - 1;
    if (n < 0) n = 0;
    out_sel = n;
}

/* Dessine le panneau : titre en rangee row, puis h lignes et le bas du
   cadre. focus : le clavier agit sur le panneau */
void out_draw(int row, int h, int focus)
{
    char t[OUTW], *s = T(T_OUTPUT);
    int i, k, a, n = out_count(), w = strlen(s) + 2;
    unsigned p;

    if (out_sel < otop) otop = out_sel;
    if (out_sel >= otop + h) otop = out_sel - h + 1;

    scr_box(row, 0, h + 2, SCOLS, A_FRAME);
    a = focus ? A_TITLE : A_FRAME;
    scr_fill(row, (SCOLS - w) / 2, w, ' ', a);
    scr_puts(row, (SCOLS - w) / 2 + 1, s, a);
    if (!oseg) return;

    p = line_at(otop);
    for (i = 0; i < h && otop + i < n; i++) {
        p = get(p, t);
        k = prg_parse(t, (char *)0, (pos_t *)0);
        a = k == 2 ? A_OERR : k == 1 ? A_OWARN : A_TEXT;
        if (otop + i == out_sel && focus) {
            a = A_SEL;
            scr_fill(row + 1 + i, TCOL0, TCOLS, ' ', a);
        } else if (otop + i == out_sel && k)
            a = A_OCUR;
        scr_puts(row + 1 + i, TCOL0, t, a);
    }
    if (n > h) {                    /* barre de defilement */
        scr_fill(row + 1, SCOLS - 1, 1, 0x18, A_SBAR);
        scr_fill(row + h, SCOLS - 1, 1, 0x19, A_SBAR);
        for (i = 2; i < h; i++)
            scr_fill(row + i, SCOLS - 1, 1, 0xB0, A_SBAR);
        k = (int)((long)otop * (h - 3) / (n - h));
        scr_fill(row + 2 + k, SCOLS - 1, 1, ' ', A_THUMB);
    }
}
