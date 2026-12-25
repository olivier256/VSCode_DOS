/*
 * OUT.C - Panneau Sortie, sous l'editeur
 *
 * Garde les lignes affichees par le compilateur ou le programme, dans un
 * bloc DOS de OUTSZ octets reserve a la premiere utilisation. Quand il
 * est plein, les plus anciennes lignes sont oubliees. Les lignes sont
 * coupees a la largeur de l'ecran des leur arrivee, et '\r' et le retour
 * arriere deplacent le point d'ecriture, comme sur un ecran.
 */

#include <dos.h>
#include <string.h>
#include "code.h"

#define OUTSZ   16384u

int out_tab = TAB_OUT;              /* onglet montre */
int out_sel = 0;                    /* ligne choisie */
int out_term = 0;                   /* le terminal est ouvert */
int out_off = 0;                    /* out_live montre out_off lignes plus haut */
int out_left = 0;                   /* la derniere ligne est l'invite du
                                       terminal quitte par F6 */
int out_row, out_col;               /* place du curseur, selon out_live */

static unsigned oseg = 0;           /* segment du bloc, 0 : pas encore reserve */
static unsigned olen = 0;           /* octets utilises */
static int nl = 0;                  /* lignes terminees par '\n' */
static int ocol = 0;                /* colonne de la derniere ligne */
static int ox = 0;                  /* point d'ecriture dans cette ligne */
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
    nl = ocol = ox = 0;
    otop = out_sel = out_left = 0;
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
        ocol = ox = 0;
    } else {
        ocol++;
        ox++;
    }
}

void out_putc(int c)
{
    if (!oseg) return;
    switch (c) {
    case '\r':
        ox = 0;
        return;
    case 0:
    case 7:
    case 0x1A:
        return;
    case '\n':
        put('\n');
        return;
    case 8:
        if (ox) ox--;
        return;
    case '\t':
        do
            out_putc(' ');
        while (ox & 7);
        return;
    }
    if (ox >= SCOLS) put('\n');
    if (ox < ocol)
        *OPTR(olen - ocol + ox++) = (unsigned char)c;
    else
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

/* Oublie la ligne en cours */
void out_unline(void)
{
    olen -= ocol;
    ocol = ox = 0;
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

/* Dessine une ligne ; rend sa nature (prg_parse) */
static int row_draw(int row, char *t, int a)
{
    int k = prg_parse(t, (char *)0, (pos_t *)0);

    if (!a) a = k == 2 ? A_OERR : k == 1 ? A_OWARN : A_OTEXT;
    scr_fill(row, 0, SCOLS, ' ', a);
    scr_puts(row, 0, t, a);
    return k;
}

/* Titre du panneau, en rangee row : les trois onglets, celui que l'on voit
   en negatif */
void out_tabs(int row)
{
    static int names[3] = { T_PROBLEMS, T_OUTPUT, T_TERM };
    char t[40];
    int i, c = 2;

    scr_fill(row, 0, SCOLS, 0xC4, A_OTEXT);
    for (i = 0; i < 3; i++) {
        strcpy(t, " ");
        strcat(t, T(names[i]));
        if (i == TAB_PROB && prob_count()) {
            strcat(t, " (");
            utos((unsigned long)prob_count(), t + strlen(t));
            strcat(t, ")");
        }
        strcat(t, " ");
        scr_puts(row, c, t, i == out_tab ? A_OSEL : A_OTEXT);
        c += strlen(t) + 2;
    }
}

/* Barre de defilement d'un panneau de h lignes, qui en contient n */
void out_bar(int row, int h, int top, int n)
{
    int i;

    if (n <= h) return;
    scr_fill(row + 1, SCOLS - 1, 1, 0x18, A_SBAR);
    scr_fill(row + h, SCOLS - 1, 1, 0x19, A_SBAR);
    for (i = 2; i < h; i++)
        scr_fill(row + i, SCOLS - 1, 1, 0xB0, A_SBAR);
    i = (int)((long)top * (h - 3) / (n - h));
    scr_fill(row + 2 + i, SCOLS - 1, 1, ' ', A_THUMB);
}

/* Dessine le panneau : titre en rangee row, puis h lignes. focus : le
   clavier agit sur le panneau, et la barre de defilement est visible */
void out_draw(int row, int h, int focus)
{
    char t[OUTW];
    int i, k, a, n = out_count();
    unsigned p;

    if (out_sel < otop) otop = out_sel;
    if (out_sel >= otop + h) otop = out_sel - h + 1;

    out_tabs(row);
    for (i = 1; i <= h; i++) scr_fill(row + i, 0, SCOLS, ' ', A_OTEXT);
    if (!oseg) return;

    p = line_at(otop);
    for (i = 0; i < h && otop + i < n; i++) {
        p = get(p, t);
        a = otop + i == out_sel;
        k = row_draw(row + 1 + i, t, a && focus ? A_OSEL : 0);
        if (a && !focus && k) row_draw(row + 1 + i, t, A_OCUR);
    }
    if (focus) out_bar(row, h, otop, n);
}

/*
 * Pendant qu'un programme tourne : montre les h dernieres lignes a partir
 * de la rangee row, et place le curseur. S'il n'y a pas de nouvelle ligne
 * depuis la derniere fois, seule la ligne en cours est redessinee ; force
 * redessine tout, y compris le reste de l'ecran. Avec out_off, on regarde
 * plus haut, et le curseur est cache.
 */
void out_live(int row, int h, int force)
{
    static int last = -1;
    char t[OUTW];
    unsigned char far *p;
    unsigned i;
    int k, n = nl < h ? nl : h - 1;     /* lignes au-dessus de la derniere */

    if (!oseg) return;
    p = OPTR(0);
    i = olen - ocol;
    if (out_off > nl - n) out_off = nl - n;
    if (out_off < 0) out_off = 0;
    if (out_off) {
        i = line_at(nl - n - out_off);
        for (k = 0; k < h; k++) {
            i = get(i, t);
            row_draw(row + k, t, 0);
        }
        scr_rows(0, SROWS, 1);
        scr_cursor(SROWS, 0);
        return;
    }
    if (nl != last || force) {
        for (k = 0; k < n; k++)
            for (i--; i > 0 && p[i - 1] != '\n'; i--)
                ;
        for (k = 0; k < n; k++) {
            i = get(i, t);
            row_draw(row + k, t, 0);
        }
        for (k = n + 1; k < h; k++)
            scr_fill(row + k, 0, SCOLS, ' ', A_OTEXT);
        last = nl;
    }
    get(i, t);
    row_draw(row + n, t, 0);
    if (force) scr_rows(0, SROWS, 1);
    else scr_rows(row, h, 0);
    out_row = row + n;
    out_col = ox < SCOLS ? ox : SCOLS - 1;
    scr_cursor(out_row, out_col);
}
