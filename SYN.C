/*
 * SYN.C - Coloration syntaxique du C
 *
 * syn_line() parcourt une ligne caractere par caractere, avec un petit
 * automate, et change la couleur des cases deja dessinees par
 * lay_row(). La selection garde ses couleurs.
 *
 * Une ligne ne se colore pas seule : elle peut commencer au milieu d'un
 * commentaire ouvert bien plus haut. L'etat au debut d'une ligne vaut :
 *   M_CODE  du code
 *   M_COM   l'interieur d'un commentaire
 *   M_STR   la suite d'une chaine (ligne precedente finie par \)
 *   M_LCOM  la suite d'un commentaire // (idem)
 *
 * Pour ne pas relire le fichier depuis le debut a chaque affichage, on
 * garde des reperes : l'etat au debut de quelques lignes, espacees d'au
 * moins ckstep octets. BUF.C note dans buf_chg la plus petite position
 * modifiee : les reperes situes au-dela sont oublies. Quand la table
 * est pleine, on garde un repere sur deux et on double l'ecart : elle
 * convient donc a toutes les tailles de fichier.
 */

#include <string.h>
#include "code.h"

#define M_CODE  0
#define M_COM   1
#define M_STR   2
#define M_LCOM  3
#define M_CHR   4                   /* 'c' : jamais en debut de ligne */
#define M_INC   5                   /* <fichier.h> : idem */

#define NCK     64                  /* reperes */
#define CKSTEP  1024L               /* ecart de depart, en octets */

static pos_t ck[NCK];               /* debut de ligne... */
static char  ckst[NCK];             /* ...et son etat */
static int   nck = 0;
static long  ckstep = CKSTEP;

#define WMAX    10                  /* plus long mot-cle, zero final compris */

/* C ANSI, et les mots propres aux compilateurs du DOS */
static char *kw[] = {
    "asm", "auto", "break", "case", "cdecl", "char", "const", "continue",
    "default", "do", "double", "else", "enum", "extern", "far", "float",
    "for", "goto", "huge", "if", "int", "interrupt", "long", "near",
    "pascal", "register", "return", "short", "signed", "sizeof", "static",
    "struct", "switch", "typedef", "union", "unsigned", "void",
    "volatile", "while", 0
};

/* La ligne en cours de coloration */
static cell_t *sout;                /* cases a colorer, ou 0 */
static long sx;                     /* premiere colonne visible */
static int sn;                      /* nombre de cases */

/* Colore les colonnes a a b - 1 */
static void paint(long a, long b, int attr)
{
    cell_t *d;

    if (!sout) return;
    a -= sx;
    b -= sx;
    if (a < 0) a = 0;
    if (b > sn) b = sn;
    for (d = sout + (int)a; a < b; a++, d++)
        if ((*d >> 8) == A_TEXT)
            *d = (cell_t)((attr << 8) | (*d & 0xFF));
}

int syn_iskw(char *w)
{
    char **k;

    for (k = kw; *k; k++)
        if (**k == *w && strcmp(*k, w) == 0) return 1;
    return 0;
}

static int isdig(int c)
{
    return c >= '0' && c <= '9';
}

int syn_isid(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || isdig(c) || c == '_';
}

/*
 * Colore la ligne r dans out (0 : on ne veut que l'etat), dont la
 * premiere case est la colonne x0. *st : etat au debut de la ligne,
 * puis au debut de la suivante. Rend le debut de la ligne suivante.
 */
pos_t syn_line(pos_t r, int *st, cell_t *out, long x0, int ncols)
{
    unsigned char far *p = 0;
    unsigned n = 0;
    pos_t pos, L = BLEN();
    long col = 0, t = 0;            /* t : colonne ou commence l'element */
    int c, prev = 0;                /* prev : caractere precedent */
    int mode = *st;
    int esc = 0;                    /* le caractere suit un \ */
    int blank = 1;                  /* rien que des blancs jusqu'ici */
    int dir = 0;                    /* dans le nom d'une directive # */
    int inc = 0;                    /* apres #include */
    int wn = 0;                     /* longueur du mot en cours */
    char w[WMAX + 1];

    w[0] = 0;
    sout = out;
    sx = x0;
    sn = ncols;

    for (pos = r; ; pos++) {
        if (pos < L) {
            if (n == 0) p = buf_span(pos, &n);
            c = *p++;
            n--;
        } else
            c = '\n';

        switch (mode) {
        case M_CODE:
            if (syn_isid(c) || (wn && isdig(w[0]) &&        /* 1.5  1e-5 */
                    (c == '.' || ((c == '+' || c == '-') &&
                     (prev == 'e' || prev == 'E') && w[1] != 'x' && w[1] != 'X')))) {
                if (wn == 0) {
                    if (!dir) t = col;
                    w[1] = 0;
                }
                if (wn < WMAX) w[wn++] = (char)c;
                blank = 0;
                break;
            }
            if (wn) {                       /* fin d'un mot */
                w[wn < WMAX ? wn : WMAX - 1] = 0;
                if (dir) {
                    paint(t, col, A_CPRE);
                    inc = strcmp(w, "include") == 0;
                    dir = 0;
                } else if (isdig(w[0]))
                    paint(t, col, A_CNUM);
                else if (wn < WMAX && syn_iskw(w))
                    paint(t, col, A_CKEY);
                wn = 0;
            }
            if (c == '/' && prev == '/') {
                mode = M_LCOM;
                t = col - 1;
            } else if (c == '*' && prev == '/') {
                mode = M_COM;
                t = col - 1;
                c = 0;                      /* l'etoile ne ferme pas */
            } else if (c == '"') {
                mode = M_STR;
                t = col;
                esc = 0;
            } else if (c == '\'') {
                mode = M_CHR;
                t = col;
                esc = 0;
            } else if (c == '<' && inc) {
                mode = M_INC;
                t = col;
            } else if (c == '#' && blank) {
                dir = 1;
                t = col;
            }
            if (c != ' ' && c != '\t') blank = 0;
            break;

        case M_STR:
        case M_CHR:
            if (c == '\n')
                paint(t, col, A_CSTR);
            else if (esc)
                esc = 0;
            else if (c == '\\')
                esc = 1;
            else if (c == (mode == M_STR ? '"' : '\'')) {
                paint(t, col + 1, A_CSTR);
                mode = M_CODE;
                blank = 0;
            }
            break;

        case M_INC:
            if (c == '>' || c == '\n') {
                paint(t, c == '>' ? col + 1 : col, A_CSTR);
                mode = M_CODE;
            }
            break;

        case M_COM:
            if (c == '\n')
                paint(t, col, A_CCOM);
            else if (c == '/' && prev == '*') {
                paint(t, col + 1, A_CCOM);
                mode = M_CODE;
                c = ' ';                    /* ce / n'en ouvre pas un autre */
            }
            break;

        case M_LCOM:
            if (c == '\n') paint(t, col, A_CCOM);
            break;
        }

        if (c == '\n') break;
        prev = c;
        if (out)
            col += (c == '\t') ? lay_tab - (int)(col % lay_tab) : 1;
    }

    if (mode == M_COM || (mode == M_STR && esc) || (mode == M_LCOM && prev == '\\'))
        *st = mode;
    else
        *st = M_CODE;
    return pos + 1;
}

/* Etat au debut de la ligne r */
int syn_state(pos_t r)
{
    pos_t q;
    int i, st;

    while (nck > 0 && ck[nck - 1] > buf_chg) nck--;
    buf_chg = NOCHG;
    if (nck == 0) {
        ck[0] = 0;
        ckst[0] = M_CODE;
        nck = 1;
        ckstep = CKSTEP;
    }
    for (i = nck - 1; ck[i] > r; i--)
        ;
    q = ck[i];
    st = ckst[i];
    while (q < r) {
        q = syn_line(q, &st, (cell_t *)0, 0L, 0);
        if (q <= r && q - ck[nck - 1] >= ckstep) {
            if (nck == NCK) {               /* un repere sur deux */
                for (i = 1; i < NCK / 2; i++) {
                    ck[i] = ck[2 * i];
                    ckst[i] = ckst[2 * i];
                }
                nck = NCK / 2;
                ckstep *= 2;
                if (q - ck[nck - 1] < ckstep) continue;
            }
            ck[nck] = q;
            ckst[nck++] = (char)st;
        }
    }
    return st;
}

/*
 * Accolade ouvrante en p, dans la ligne r : cherche celle qui la ferme,
 * sans tenir compte de ce qui est dans les chaines et les commentaires.
 * Rend 0 si p est lui-meme dans une chaine ou un commentaire. Sinon, met
 * dans *m la place de l'accolade fermante, ou NOPOS.
 */
int syn_match(pos_t r, pos_t p, pos_t *m)
{
    unsigned char far *s = 0;
    unsigned n = 0;
    pos_t pos, L = BLEN();
    int c, prev = 0, esc = 0, depth = 0, mode = syn_state(r);

    *m = NOPOS;
    for (pos = r; pos < L; pos++) {
        if (n == 0) s = buf_span(pos, &n);
        c = *s++;
        n--;
        if (pos == p && mode != M_CODE) return 0;

        switch (mode) {
        case M_CODE:
            if (c == '/' && prev == '/')
                mode = M_LCOM;
            else if (c == '*' && prev == '/') {
                mode = M_COM;
                c = 0;                      /* l'etoile ne ferme pas */
            } else if (c == '"' || c == '\'') {
                mode = c == '"' ? M_STR : M_CHR;
                esc = 0;
            } else if (pos >= p) {
                if (c == '{') depth++;
                if (c == '}' && --depth == 0) {
                    *m = pos;
                    return 1;
                }
            }
            break;
        case M_STR:
        case M_CHR:
            if (esc)
                esc = 0;
            else if (c == '\\')
                esc = 1;
            else if (c == '\n' || c == (mode == M_STR ? '"' : '\''))
                mode = M_CODE;
            break;
        case M_COM:
            if (c == '/' && prev == '*') {
                mode = M_CODE;
                c = ' ';
            }
            break;
        case M_LCOM:
            if (c == '\n' && prev != '\\') mode = M_CODE;
            break;
        }
        prev = c;
    }
    return 1;
}

/* Le nom est-il celui d'un source C (.C ou .H) ? */
int syn_isc(char *name)
{
    int n = strlen(name);

    return n > 2 && name[n - 2] == '.' &&
           (name[n - 1] == 'C' || name[n - 1] == 'c' ||
            name[n - 1] == 'H' || name[n - 1] == 'h');
}
