/*
 * POS.C - Derniere position du curseur dans chaque fichier
 *
 * Quand on revient a un fichier, le curseur et l'ecran sont la ou on les
 * avait laisses. Les PMAX derniers fichiers sont retenus, le plus recent
 * en tete, dans un bloc DOS. En quittant, on les ecrit dans CODE.POS, a
 * cote de CODE.EXE : une ligne NOM=ligne colonne premiere_ligne_affichee
 * par fichier. Sans memoire ou sans CODE.POS, on commence simplement au
 * debut : ce n'est jamais une erreur.
 */

#include <dos.h>
#include <io.h>
#include <string.h>
#include "code.h"

#define PMAX    32
#define NLEN    81

struct rec {
    char  name[NLEN + 1];
    pos_t line, col, top;
};

static struct rec far *recs = 0;
static int nrec = 0;

static int find(char *name)
{
    int i, j;

    for (i = 0; i < nrec; i++) {
        for (j = 0; name[j] && recs[i].name[j] == name[j]; j++)
            ;
        if (name[j] == recs[i].name[j]) return i;
    }
    return -1;
}

static void store(int i, char *name, pos_t line, pos_t col, pos_t top)
{
    struct rec far *r = recs + i;

    for (i = 0; (r->name[i] = name[i]) != 0; i++)
        ;
    r->line = line;
    r->col = col;
    r->top = top;
}

/* Nombre suivant de *s */
static pos_t number(char **s)
{
    pos_t v = 0;

    while (**s == ' ') (*s)++;
    for (; **s >= '0' && **s <= '9'; (*s)++) v = v * 10 + (**s - '0');
    return v;
}

void pos_init(void)
{
    unsigned seg;
    char *k, *v;
    pos_t l, c, t;

    if (allocmem((PMAX * sizeof(struct rec) + 15) >> 4, &seg) != -1) return;
    recs = (struct rec far *)MK_FP(seg, 0);
    if (!cfg_open("CODE.POS")) return;
    while (cfg_next(&k, &v)) {
        if (nrec == PMAX || strlen(k) >= NLEN || find(k) >= 0) continue;
        l = number(&v);
        c = number(&v);
        t = number(&v);
        if (l > 0 && t > 0) store(nrec++, k, l, c, t);
    }
}

void pos_put(char *name, pos_t line, pos_t col, pos_t top)
{
    int i;

    if (!recs || !name[0]) return;
    i = find(name);
    if (i < 0) i = nrec < PMAX ? nrec++ : PMAX - 1;
    for (; i > 0; i--) recs[i] = recs[i - 1];
    store(0, name, line, col, top);
}

/* Rend 0 si le fichier n'est pas connu */
int pos_get(char *name, pos_t *line, pos_t *col, pos_t *top)
{
    int i;

    if (!recs || !name[0] || (i = find(name)) < 0) return 0;
    *line = recs[i].line;
    *col = recs[i].col;
    *top = recs[i].top;
    return 1;
}

void pos_save(void)
{
    char t[NLEN + 40];
    int i, j, fd;

    if (!nrec || (fd = cfg_create("CODE.POS")) < 0) return;
    for (i = 0; i < nrec; i++) {
        for (j = 0; (t[j] = recs[i].name[j]) != 0; j++)
            ;
        strcat(t, "=");
        utos((unsigned long)recs[i].line, t + strlen(t));
        strcat(t, " ");
        utos((unsigned long)recs[i].col, t + strlen(t));
        strcat(t, " ");
        utos((unsigned long)recs[i].top, t + strlen(t));
        strcat(t, "\r\n");
        j = strlen(t);
        if (write(fd, t, j) != j) break;
    }
    close(fd);
}
