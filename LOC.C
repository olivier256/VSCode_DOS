/*
 * LOC.C - Textes de l'interface : anglais integre, ou fichier LOCALE.xx
 */

#include <ctype.h>
#include <string.h>
#include "code.h"

#define TXTMAX  8000            /* octets pour les textes d'un fichier */

char *loc[T_COUNT];

static char txt[TXTMAX];        /* textes lus dans LOCALE.xx */

void loc_init(void)
{
    struct locent *e;

    loc[T_NONE] = "";
    for (e = loc_en; e->id; e++)
        loc[e->id] = e->s;
}

/*
 * Lit LOCALE.code. Un texte ne peut pas depasser une fois et demie
 * l'anglais, plus 8 caracteres : les tampons des boites et de la barre
 * d'etat sont prevus pour. Le reste est coupe.
 */
int loc_load(char *code)
{
    char nm[13], *k, *v, *d;
    struct locent *e = loc_en, *start;
    int i, n, max;
    unsigned used = 0;

    strcpy(nm, "LOCALE.");
    n = strlen(nm);
    for (i = 0; code[i] && i < 3; i++) {
        if (!isalnum((unsigned char)code[i])) return 0;
        nm[n++] = (char)toupper(code[i]);
    }
    nm[n] = 0;
    if (i == 0 || code[i] || !cfg_open(nm)) return 0;

    while (cfg_next(&k, &v)) {
        /* les textes sont en general dans le meme ordre que loc_en :
           on cherche a partir du dernier trouve */
        start = e;
        while (strcmp(e->key, k) != 0) {
            e++;
            if (!e->id) e = loc_en;
            if (e == start) break;
        }
        if (strcmp(e->key, k) != 0) continue;   /* nom inconnu */

        max = strlen(e->s);
        max += max / 2 + 8;
        if (used + max + 1 > TXTMAX) max = TXTMAX - 1 - used;
        if (max <= 0) continue;                 /* table pleine */
        d = txt + used;
        for (n = 0; *v && n < max; v++) {
            if (*v == '\\' && v[1]) {
                v++;
                d[n++] = (char)(*v == 'n' ? '\n' : *v == 't' ? '\t' : *v);
            } else
                d[n++] = *v;
        }
        d[n] = 0;
        used += n + 1;
        loc[e->id] = d;
        e++;
        if (!e->id) e = loc_en;
    }
    return 1;
}
