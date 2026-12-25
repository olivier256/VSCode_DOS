/*
 * PROB.C - Panneau Problemes : les erreurs et les avertissements
 *
 * Apres chaque compilation, prob_scan() releve les messages du panneau
 * Sortie. MAKE et NMAKE ne recompilent que ce qui a change : les messages
 * d'un source qui n'a pas ete recompile sont donc gardes, puisqu'ils sont
 * toujours valables. Pour savoir ce qui est recompile, on regarde le nom
 * de source que chaque compilateur affiche en commencant (DEMO.C pour CL,
 * demo.c: pour TCC, Assembling: CAP.ASM pour ML).
 *
 * La liste est dans un bloc DOS, reserve au premier message. Les erreurs
 * sont en tete, puis les avertissements.
 */

#include <ctype.h>
#include <dos.h>
#include <string.h>
#include "code.h"

#define PMAX    64

int prob_sel = 0;                   /* ligne choisie */

static struct prob far *recs = 0;
static int np = 0;
static int ptop = 0;                /* premiere ligne visible */
static char pdir[81] = "";          /* repertoire de la compilation */

int prob_count(void)
{
    return np;
}

/* Nombre d'erreurs (kind = 2) ou d'avertissements (1) */
int prob_kind(int kind)
{
    int i, n = 0;

    for (i = 0; i < np; i++)
        if ((int)recs[i].kind == kind) n++;
    return n;
}

void prob_get(int i, struct prob *p)
{
    *p = recs[i];
}

char *prob_dir(void)
{
    return pdir;
}

void prob_select(int n)
{
    if (n >= np) n = np - 1;
    if (n < 0) n = 0;
    prob_sel = n;
}

static void add(struct prob *p)
{
    unsigned seg;
    char far *r;
    int i, k;

    if (!recs) {
        if (allocmem((PMAX * sizeof(struct prob) + 15) >> 4, &seg) != -1) return;
        recs = (struct prob far *)MK_FP(seg, 0);
    }
    for (i = 0; i < np; i++) {          /* ML repete certaines erreurs */
        r = (char far *)(recs + i);
        for (k = 0; k < sizeof(struct prob) && r[k] == ((char *)p)[k]; k++)
            ;
        if (k == sizeof(struct prob)) return;
    }
    if (np == PMAX) {                   /* une erreur chasse un avertissement */
        if (p->kind != 2 || recs[np - 1].kind == 2) return;
        np--;
    }
    for (i = np; i > 0 && recs[i - 1].kind < p->kind; i--)
        recs[i] = recs[i - 1];
    recs[i] = *p;
    np++;
}

/* Oublie les messages du source owner, ou, si owner est nul, les erreurs */
static void drop(char *owner)
{
    int i, j, k;

    for (i = j = 0; i < np; i++) {
        if (owner) {
            for (k = 0; owner[k] && recs[i].owner[k] == owner[k]; k++)
                ;
            if (recs[i].owner[k] == owner[k]) continue;
        } else if (recs[i].kind == 2) continue;
        if (i != j) recs[j] = recs[i];
        j++;
    }
    np = j;
}

/* Si s est un nom de source, le met dans out, sans chemin, en majuscules */
static int source(char *s, char *out)
{
    static char *ext[] = { ".C", ".CPP", ".CXX", ".ASM" };
    char t[13], *p;
    int i;

    for (p = s; *p; p++)
        if (*p == '\\' || *p == '/' || *p == ':') s = p + 1;
    if (strlen(s) > 12) return 0;
    for (i = 0; (t[i] = (char)toupper((unsigned char)s[i])) != 0; i++)
        ;
    p = strchr(t, '.');
    for (i = 0; p && p > t && i < 4; i++)
        if (strcmp(p, ext[i]) == 0) {
            strcpy(out, t);
            return 1;
        }
    return 0;
}

/* Le compilateur annonce-t-il un source ? */
static int starts(char *s, char *owner)
{
    char *p;
    int n = strlen(s);

    while (n > 0 && s[n - 1] == ' ') n--;
    if (n > 1 && s[n - 1] == ':') n--;
    s[n] = 0;
    p = strrchr(s, ' ');
    if (p && strncmp(s, "Assembling", 10) != 0) return 0;
    return source(p ? p + 1 : s, owner);
}

/* Releve les messages du panneau Sortie. ok : la compilation a reussi, il
   ne peut donc plus rester d'erreur */
void prob_scan(char *d, int ok)
{
    char t[OUTW], owner[13];
    struct prob p;
    int i;

    if (strcmp(d, pdir) != 0) {
        np = 0;
        strcpy(pdir, d);
    }
    drop("");                           /* LINK, NMAKE... */
    if (ok) drop((char *)0);
    owner[0] = 0;
    for (i = 0; i < out_count(); i++) {
        out_line(i, t);
        if (!prg_split(t, &p)) {
            if (starts(t, owner)) drop(owner);
            continue;
        }
        if (p.line || p.code[0] == 'C' || p.code[0] == 'A') {
            if (!owner[0] && source(p.file, owner)) drop(owner);
            strcpy(p.owner, owner);
        }
        add(&p);
    }
    prob_sel = ptop = 0;
}

static void copy(char *t, char *s, int max)
{
    while (*s && max-- > 0) *t++ = *s++;
}

/* Dessine le panneau, comme out_draw() */
void prob_draw(int row, int h, int focus)
{
    struct prob p;
    char t[SCOLS + 1], num[12], *f, *s;
    int i, n, a;

    out_tabs(row);
    for (i = 1; i <= h; i++) scr_fill(row + i, 0, SCOLS, ' ', A_OTEXT);
    if (!np) {
        scr_puts(row + 1, 1, T(T_NOPROB), A_OTEXT);
        return;
    }
    if (prob_sel < ptop) ptop = prob_sel;
    if (prob_sel >= ptop + h) ptop = prob_sel - h + 1;
    for (i = 0; i < h && ptop + i < np; i++) {
        p = recs[ptop + i];
        memset(t, ' ', SCOLS);
        t[SCOLS] = 0;
        copy(t + 1, T(p.kind == 2 ? T_PERROR : T_PWARN), 8);
        for (f = s = p.file; *s; s++)
            if (*s == '\\' || *s == '/' || *s == ':') f = s + 1;
        copy(t + 10, f, 12);
        if (p.line) {
            utos((unsigned long)p.line, num);
            n = strlen(num);
            if (n <= 5) copy(t + 27 - n, num, n);
        }
        copy(t + 29, p.msg, 43);
        copy(t + 73, p.code, 5);
        a = p.kind == 2 ? A_OERR : A_OWARN;
        if (ptop + i == prob_sel) a = focus ? A_OSEL : A_OCUR;
        scr_puts(row + 1 + i, 0, t, a);
    }
    if (focus) out_bar(row, h, ptop, np);
}
