/*
 * LAY.C - Affichage d'une ligne du texte et calcul des colonnes
 *
 * Le texte est un flux d'octets ; '\n' termine chaque ligne. Une ligne
 * de texte occupe une rangee d'ecran et une seule : elle n'est jamais
 * coupee. Ce qui depasse est cache, et la fenetre defile de cote :
 * lay_x est la premiere colonne visible.
 *
 * Une ligne est designee par la position r de son premier caractere.
 * La fin du texte se comporte comme un '\n' virtuel en position L :
 * row_next() rend L + 1 pour la derniere ligne.
 *
 * Les colonnes sont comptees a partir de 0, tabulations developpees.
 */

#include "vscode.h"

int  lay_tab = TABW;        /* taquets de tabulation */
long lay_x = 0;             /* premiere colonne visible */
long lay_len = 0;           /* largeur de la derniere ligne dessinee */
pos_t lay_sa = 0, lay_sb = 0; /* selection [lay_sa, lay_sb) */

#define CELL(a, c)  ((cell_t)(((a) << 8) | (c)))

/* Largeur du caractere c place en colonne col */
static int cwidth(int c, long col)
{
    return (c == '\t') ? lay_tab - (int)(col % lay_tab) : 1;
}

/* Debut de la ligne qui suit celle qui contient r ; L + 1 s'il n'y en a pas */
pos_t row_next(pos_t r)
{
    pos_t e = buf_find(r, '\n');

    return (e == NOPOS ? BLEN() : e) + 1;
}

/* Debut de la ligne qui contient la position p */
pos_t row_start(pos_t p)
{
    pos_t r = buf_rfind(p, '\n');

    return r == NOPOS ? 0 : r + 1;
}

/* Dessine dans out les colonnes lay_x a lay_x + ncols - 1 de la ligne r ;
   rend le debut de la ligne suivante */
pos_t lay_row(pos_t r, cell_t *out, int ncols)
{
    unsigned char far *p = 0;
    unsigned n = 0;
    pos_t pos, L = BLEN();
    long x = -lay_x;                /* colonne, relative a la fenetre */
    int c, i, w, a;

    for (i = 0; i < ncols; i++)
        out[i] = CELL(A_TEXT, ' ');
    for (pos = r; pos < L; pos++) {
        if (n == 0) p = buf_span(pos, &n);
        c = *p++;
        n--;
        a = (pos >= lay_sa && pos < lay_sb) ? A_SEL : A_TEXT;
        if (c == '\n') {            /* saut de ligne selectionne : une case */
            if (a == A_SEL && x >= 0 && x < ncols) out[(int)x] = CELL(a, ' ');
            break;
        }
        w = cwidth(c, x + lay_x);
        if (c == '\t') c = ' ';
        for (; w > 0; w--, x++)
            if (x >= 0 && x < ncols) out[(int)x] = CELL(a, c);
    }
    lay_len = x + lay_x;
    return pos + 1;
}

/* Largeur de la plus longue ligne du texte (65000 au plus) */
long lay_width(void)
{
    unsigned char far *p;
    unsigned n, col = 0, max = 0;
    pos_t pos = 0, L = BLEN();

    while (pos < L) {
        p = buf_span(pos, &n);
        pos += n;
        for (; n > 0; n--, p++) {
            if (*p == '\n')
                col = 0;
            else if (col < 65000u) {
                col += (*p == '\t') ? lay_tab - col % lay_tab : 1;
                if (col > max) max = col;
            }
        }
    }
    return max;
}

/* Colonne de la position p dans la ligne r */
long col_of(pos_t r, pos_t p)
{
    unsigned char far *s = 0;
    unsigned n = 0;
    long col = 0;

    for (; r < p; r++) {
        if (n == 0) s = buf_span(r, &n);
        col += cwidth(*s++, col);
        n--;
    }
    return col;
}

/* Position de la ligne r la plus proche de la colonne goal */
pos_t pos_at_col(pos_t r, long goal)
{
    unsigned char far *s = 0;
    unsigned n = 0;
    pos_t L = BLEN();
    long col = 0;

    for (; r < L; r++) {
        if (n == 0) s = buf_span(r, &n);
        if (*s == '\n') break;
        col += cwidth(*s++, col);
        if (col > goal) break;
        n--;
    }
    return r;
}
