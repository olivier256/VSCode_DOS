/*
 * STK.C - La fonction ou l'on se trouve, rappelee en haut du texte
 * (Sticky Scroll dans VS Code)
 *
 * On garde la place de chaque fonction du document : son nom, et son }. La
 * liste est relevee par doc_ranges() (DOC.C) quand le clavier se repose ;
 * entre-temps, stk_move() la decale a chaque modification du texte.
 *
 * Si une touche interrompt le releve, ce qui suit la derniere fonction
 * relevee vient de la liste precedente : elle reste utilisable.
 */

#include <dos.h>
#include <string.h>
#include "code.h"

#define SMAXF   512                 /* fonctions : 4 Ko */

struct range {
    pos_t name, end;                /* le nom ; le } final */
};

int stk_on = 1;                     /* reglage */
int stk_c = 0;                      /* le document est du C */

static struct range far *tab = 0;
static int n = 0;                   /* fonctions dans tab */
static int k;                       /* ...deja relevees */
static int known = 0;               /* le document a ete releve une fois */
static unsigned long gen;           /* buf_gen lors du releve */

/* n0 octets inseres en p, ou -n0 supprimes */
static void stk_move(pos_t p, pos_t n0)
{
    struct range far *r = tab, far *w = tab;
    pos_t e = n0 < 0 ? p - n0 : p;  /* fin de ce qui est supprime */
    int i;

    if (p == 0 && n0 <= 0 && e == BLEN()) {     /* un autre document */
        n = known = 0;
        return;
    }
    for (i = 0; i < n; i++, r++) {
        if (r->name >= p && r->name < e) continue;      /* supprimee */
        w->name = r->name >= e ? r->name + n0 : r->name;
        w->end = r->end >= e ? r->end + n0 : r->end > p ? p : r->end;
        w++;
    }
    n = (int)(w - tab);
}

void stk_init(void)
{
    unsigned seg;

    if (allocmem(SMAXF * sizeof(struct range) / 16, &seg) != -1) return;
    tab = (struct range far *)MK_FP(seg, 0);
    buf_moved = stk_move;
}

/* Faut-il refaire le releve ? 2 : il n'a jamais ete fait */
int stk_due(void)
{
    if (!tab || !stk_on || !stk_c) return 0;
    return !known ? 2 : gen != buf_gen;
}

static void add(pos_t name, pos_t end)
{
    if (k == SMAXF) return;
    tab[k].name = name;
    tab[k].end = end;
    k++;
}

/* Rend 0 si une touche a interrompu le releve */
int stk_scan(void)
{
    int i, all;
    pos_t e;

    k = 0;
    all = doc_ranges(add);
    if (all) {
        n = k;
        gen = buf_gen;
        known = 1;
    } else {
        e = k ? tab[k - 1].end : 0;
        for (i = k; i < n; i++)
            if (tab[i].name > e) tab[k++] = tab[i];
        n = k;
    }
    return all;
}

/* Rangees a reserver au rappel dans ce document */
int stk_rows(void)
{
    return stk_on && stk_c && n ? STKH : 0;
}

/* Nom de la fonction a rappeler quand la rangee top est en haut de l'ecran ;
   NOPOS : aucune. Le nom doit etre au-dessus, et le } sous le rappel. */
pos_t stk_at(pos_t top)
{
    int a = 0, b = n, m;
    pos_t p;

    if (!stk_on || !stk_c) return NOPOS;
    while (a < b) {                     /* la derniere dont le nom < top */
        m = (a + b) / 2;
        if (tab[m].name < top) a = m + 1;
        else b = m;
    }
    if (a-- == 0) return NOPOS;
    p = top;
    for (m = 0; m < STKH; m++) p = row_next(p);
    return tab[a].end >= p ? tab[a].name : NOPOS;
}
