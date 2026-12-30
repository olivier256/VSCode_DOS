/*
 * FUN.C - Boites "Aller a la fonction" et "Aller aux appels"
 *
 * Un champ, et une liste : les fonctions definies dans le document
 * (doc_funcs, DOC.C), dans l'ordre du texte, ou les appels de la fonction
 * sous le curseur (doc_uses). Le champ garde le clavier : ce que l'on tape
 * filtre la liste, et les fleches y choisissent.
 *
 * La liste est refaite a chaque ouverture. Elle est rangee dans un bloc
 * DOS, reserve le temps de la boite : les elements, puis les numeros de
 * ceux que le filtre retient.
 */

#include <dos.h>
#include <string.h>
#include <ctype.h>
#include "code.h"

#define FNMAX   780                 /* fonctions : 32 Ko environ */
#define FNMIN   90
#define FLEN    32                  /* nom, zero final compris (voir DOC.C) */

struct fn {
    char  name[FLEN];
    pos_t p, line;
};

/* Un appel */
struct use {
    char  file[13];
    char  text[USEW];               /* debut de la ligne */
    char  here;                     /* dans le document */
    pos_t p, line;
};
#define UMAX    400                 /* 30 Ko environ */
#define UMIN    50

static struct fn far *fns;
static struct use far *us;          /* liste des appels ; 0 : des fonctions */
static int far *sel;                /* elements retenus par le filtre */
static int nfn, maxfn;
static char *base;                  /* nom du document, sans chemin */

static char field[FLEN], last[FLEN];
static struct dctl ctl[5];          /* libelle, champ, liste, OK, Annuler */

static void add(char *name, pos_t p, pos_t line)
{
    struct fn far *f = fns + nfn;
    int i = 0;

    if (nfn == maxfn) return;
    while ((f->name[i] = name[i]) != 0) i++;
    f->p = p;
    f->line = line;
    nfn++;
}

/* Rangee i de la liste : le nom, et la ligne a droite */
static char *row(int i)
{
    static char t[SCOLS];
    char num[12];
    struct fn far *f = fns + sel[i];
    int w = ctl[2].w - 5, n;

    memset(t, ' ', w);
    t[w] = 0;
    for (n = 0; f->name[n]; n++) t[n] = f->name[n];
    utos((unsigned long)f->line, num);
    n = strlen(num);
    memcpy(t + w - n, num, n);
    return t;
}

/* Ou se trouve s dans f, sans tenir compte de la casse ; -1 :
   nulle part */
static int where(char far *f, char *s)
{
    int i, j;

    for (i = 0; ; i++) {
        for (j = 0; s[j] && toupper((unsigned char)f[i + j]) ==
                            toupper((unsigned char)s[j]); j++)
            ;
        if (!s[j]) return i;
        if (!f[i]) return -1;
    }
}

static void add_use(char *file, pos_t p, pos_t line, char *text)
{
    struct use far *u = us + nfn;
    int i;

    if (nfn == maxfn) return;
    for (i = 0; i < 12 && file[i]; i++) u->file[i] = file[i];
    u->file[i] = 0;
    for (i = 0; (u->text[i] = text[i]) != 0; i++)
        ;
    u->here = (char)(file == base);
    u->p = p;
    u->line = line;
    nfn++;
}

/* Oublie les appels de file, qui sont les derniers */
static void drop_use(char *file)
{
    int k;

    for (; nfn > 0; nfn--) {
        for (k = 0; file[k] && us[nfn - 1].file[k] == file[k]; k++)
            ;
        if (us[nfn - 1].file[k] != file[k]) break;
    }
}

/* Rangee i : le fichier, la ligne et son texte */
static char *use_row(int i)
{
    static char t[SCOLS];
    char num[12];
    struct use far *u = us + sel[i];
    int w = ctl[2].w - 5, n;

    memset(t, ' ', w);
    t[w] = 0;
    for (n = 0; u->file[n]; n++) t[n] = u->file[n];
    utos((unsigned long)u->line, num);
    n = strlen(num);
    memcpy(t + 19 - n, num, n);
    for (n = 0; u->text[n] && 21 + n < w; n++) t[21 + n] = u->text[n];
    return t;
}

/* Refait la liste d'apres le champ. On propose le premier nom qui commence
   par ce texte, sinon le premier qui le contient. */
static void filter(void)
{
    struct dctl *c = ctl + 2;
    int i, k, best = -1;

    c->n = c->val = c->top = 0;
    for (i = 0; i < nfn; i++) {
        if (!us)
            k = where(fns[i].name, field);
        else if ((k = where(us[i].file, field)) < 0 &&
                 where(us[i].text, field) >= 0)
            k = 1;
        if (k < 0) continue;
        if (k == 0 && best < 0) best = c->n;
        sel[c->n++] = i;
    }
    if (best > 0) c->val = best;
    strcpy(last, field);
}

static int hook(struct dlg *d, int ev, int i)
{
    if (ev == DE_EDIT && strcmp(field, last) != 0) filter();
    return ev == DE_ENTER && ctl[2].n > 0;
}

/* Reserve un bloc pour max elements de size octets, ou moins, mais au
   moins min ; rend son segment, 0 si la memoire manque */
static unsigned room(int max, int min, int size)
{
    unsigned seg;

    for (maxfn = max; maxfn >= min; maxfn /= 2)
        if (allocmem((maxfn * (size + sizeof(int)) + 15) >> 4, &seg) == -1) {
            nfn = 0;
            return seg;
        }
    return 0;
}

/* Montre la boite, large de w, l'element cur choisi. Rend l'element choisi
   par l'utilisateur, -1 s'il annule. */
static int box(char *title, char *label, int w, int cur)
{
    struct dlg d;
    struct dctl *c = ctl;
    int r, nr;

    memset(ctl, 0, sizeof(ctl));
    memset(&d, 0, sizeof(d));
    d.w = w;
    c[0].type = DC_TEXT;
    c[0].row = c[1].row = 2;
    c[0].col = 2;
    c[0].text = label;
    c[1].type = DC_EDIT;
    c[1].col = 14;
    c[1].w = d.w - 17;
    c[1].buf = field;
    c[1].max = FLEN - 1;
    c[2].type = DC_LIST;
    c[2].row = 4;
    c[2].col = 2;
    c[2].w = d.w - 4;
    c[2].h = 14 + SROWS - 25;
    c[2].cols = 1;
    c[2].get = us ? use_row : row;
    c[3].type = c[4].type = DC_BTN;
    c[3].text = T(T_OK);
    c[4].text = T(T_CANCEL);
    d.title = title;
    d.sep = c[2].row + c[2].h;
    d.h = d.sep + 3;
    d.c = ctl;
    d.nc = 5;
    d.focus = 1;
    d.def = 3;
    d.cancel = 4;
    d.hook = hook;

    field[0] = 0;
    filter();
    c[2].val = cur;
    nr = c[2].h - 2;                    /* au milieu de la liste */
    c[2].top = c[2].val - nr / 2;
    if (c[2].top > nfn - nr) c[2].top = nfn - nr;
    if (c[2].top < 0) c[2].top = 0;

    r = dlg_run(&d);
    return r == d.cancel ? -1 : sel[c[2].val];
}

/*
 * Aller a la fonction. line : la ligne du curseur ; la fonction ou il se
 * trouve est proposee. Rend 1 et la position choisie dans *p ; 0 :
 * Annuler ; -1 : aucune fonction ; -2 : memoire insuffisante.
 */
int fun_box(pos_t line, pos_t *p)
{
    unsigned seg;
    int i, r;

    if ((seg = room(FNMAX, FNMIN, sizeof(struct fn))) == 0) return -2;
    us = 0;
    fns = (struct fn far *)MK_FP(seg, 0);
    sel = (int far *)(fns + maxfn);
    doc_funcs(add);
    r = -1;
    if (nfn) {
        for (i = 0; i + 1 < nfn && fns[i + 1].line <= line; i++)
            ;
        i = box(T(T_FUNC), T(T_FUNCNAME), 56, i);
        if (i >= 0) *p = fns[i].p;
        r = i >= 0;
    }
    freemem(seg);
    return r;
}

/*
 * Aller aux appels de la fonction sous p, dans le document fname. line : la
 * ligne du curseur ; l'appel qui s'y trouve est propose. Rend comme
 * fun_box(), avec dans file (13 octets) le fichier, sans chemin.
 */
int use_box(pos_t p, char *fname, pos_t line, char *file, pos_t *to)
{
    char nm[FLEN], t[80], *q;
    unsigned seg;
    int i, r, cur = 0;

    if ((seg = room(UMAX, UMIN, sizeof(struct use))) == 0) return -2;
    us = (struct use far *)MK_FP(seg, 0);
    sel = (int far *)(us + maxfn);
    for (base = q = fname; *q; q++)
        if (*q == '\\' || *q == ':' || *q == '/') base = q + 1;
    r = -1;
    if (doc_uses(p, fname, nm, add_use, drop_use) && nfn) {
        for (i = 0; i < nfn && us[i].here; i++)     /* il est en tete */
            if (us[i].line == line) cur = i;
        strcpy(t, T(T_USES));
        strcat(t, nm);
        strcat(t, " (");
        utos((unsigned long)nfn, t + strlen(t));
        strcat(t, ")");
        i = box(t, T(T_FILTER), SCOLS - 2, cur);
        r = i >= 0;
        if (r) {
            *to = us[i].p;
            for (cur = 0; (file[cur] = us[i].file[cur]) != 0; cur++)
                ;
        }
    }
    freemem(seg);
    return r;
}
