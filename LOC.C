/*
 * LOC.C - Choix de la langue de l'interface (voir LOC.H)
 */

#include <stdlib.h>
#include "loc.h"

static struct lang {
    char code[3];
    struct locent *tab;
} langs[] = {
    { "FR", loc_fr },
    { "EN", loc_en }
};

#define NLANG ((int)(sizeof(langs) / sizeof(langs[0])))

char *loc[T_COUNT];

static void use(struct locent *e)
{
    for (; e->id; e++)
        loc[e->id] = e->s;
}

int loc_set(char *code)
{
    int i;

    for (i = 0; i < NLANG; i++)
        if ((code[0] & 0xDF) == langs[i].code[0] &&
            (code[1] & 0xDF) == langs[i].code[1]) {
            use(langs[i].tab);
            return 1;
        }
    return 0;
}

void loc_init(void)
{
    char *s = getenv("VSCLANG");

    use(loc_fr);
    if (s && s[0]) loc_set(s);
}
