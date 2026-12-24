/*
 * FUN.C - Boite "Aller a la fonction"
 *
 * Un champ, et la liste des fonctions definies dans le document
 * (doc_funcs, DOC.C), dans l'ordre du texte. Le champ garde le clavier :
 * ce que l'on tape filtre la liste, et les fleches y choisissent.
 *
 * La liste est refaite a chaque ouverture. Elle est rangee dans un bloc
 * DOS, reserve le temps de la boite : les fonctions, puis les numeros de
 * celles que le filtre retient.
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

static struct fn far *fns;
static int far *sel;                /* fonctions retenues par le filtre */
static int nfn, maxfn;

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

/* Ou se trouve s dans le nom de f, sans tenir compte de la casse ; -1 :
   nulle part */
static int where(struct fn far *f, char *s)
{
    int i, j;

    for (i = 0; ; i++) {
        for (j = 0; s[j] && toupper(f->name[i + j]) == toupper(s[j]); j++)
            ;
        if (!s[j]) return i;
        if (!f->name[i]) return -1;
    }
}

/* Refait la liste d'apres le champ. On propose le premier nom qui commence
   par ce texte, sinon le premier qui le contient. */
static void filter(void)
{
    struct dctl *c = ctl + 2;
    int i, k, best = -1;

    c->n = c->val = c->top = 0;
    for (i = 0; i < nfn; i++) {
        k = where(fns + i, field);
        if (k < 0) continue;
        if (k == 0 && best < 0) best = c->n;
        sel[c->n++] = i;
    }
    if (best > 0) c->val = best;
    strcpy(last, field);
}

#pragma warn -par
static int hook(struct dlg *d, int ev, int i)
{
    if (ev == DE_EDIT && strcmp(field, last) != 0) filter();
    return ev == DE_ENTER && ctl[2].n > 0;
}
#pragma warn .par

/*
 * line : la ligne du curseur ; la fonction ou il se trouve est proposee.
 * Rend 1 et la position choisie dans *p ; 0 : Annuler ; -1 : aucune
 * fonction ; -2 : memoire insuffisante.
 */
int fun_box(pos_t line, pos_t *p)
{
    struct dlg d;
    struct dctl *c = ctl;
    unsigned seg;
    int r, i, nr;

    for (maxfn = FNMAX; ; maxfn /= 2) {
        if (maxfn < FNMIN) return -2;
        if (allocmem((maxfn * (sizeof(struct fn) + sizeof(int)) + 15) >> 4,
                     &seg) == -1) break;
    }
    fns = (struct fn far *)MK_FP(seg, 0);
    sel = (int far *)(fns + maxfn);
    nfn = 0;
    doc_funcs(add);
    if (!nfn) {
        freemem(seg);
        return -1;
    }

    memset(ctl, 0, sizeof(ctl));
    memset(&d, 0, sizeof(d));
    d.w = 56;
    c[0].type = DC_TEXT;
    c[0].row = c[1].row = 2;
    c[0].col = 2;
    c[0].text = T(T_FUNCNAME);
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
    c[2].get = row;
    c[3].type = c[4].type = DC_BTN;
    c[3].text = T(T_OK);
    c[4].text = T(T_CANCEL);
    d.title = T(T_FUNC);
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
    for (i = 0; i < nfn && fns[i].line <= line; i++) c[2].val = i;
    nr = c[2].h - 2;                    /* au milieu de la liste */
    c[2].top = c[2].val - nr / 2;
    if (c[2].top > nfn - nr) c[2].top = nfn - nr;
    if (c[2].top < 0) c[2].top = 0;

    r = dlg_run(&d);
    if (r != d.cancel) *p = fns[sel[c[2].val]].p;
    freemem(seg);
    return r != d.cancel;
}
