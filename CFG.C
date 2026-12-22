/*
 * CFG.C - Fichiers de reglages : CODE.CFG et LOCALE.xx
 *
 * Fichiers texte places a cote de CODE.EXE, une ligne NOM=valeur par
 * reglage. Une ligne vide ou qui commence par # ou ; est ignoree. La
 * valeur peut etre entre guillemets, pour garder les espaces du debut
 * et de la fin.
 */

#include <ctype.h>
#include <fcntl.h>
#include <io.h>
#include <string.h>
#include "code.h"

#define LINEMAX 700                 /* la plus longue ligne utile */

static char dir[81] = "";           /* repertoire de CODE.EXE, avec \ final */
static char line[LINEMAX];
static char rbuf[256];
static int fd = -1, rlen = 0, rpos = 0;

/* exe : argv[0], le nom complet du programme (DOS 3.0 et suivants) */
void cfg_init(char *exe)
{
    char *p, *b = exe;

    for (p = exe; *p; p++)
        if (*p == '\\' || *p == '/' || *p == ':') b = p + 1;
    if (b - exe < (int)sizeof(dir)) {
        memcpy(dir, exe, (int)(b - exe));
        dir[(int)(b - exe)] = 0;
    }
}

/* Ouvre le fichier name (nom sans chemin) ; rend 0 s'il est introuvable */
int cfg_open(char *name)
{
    char t[96];

    strcpy(t, dir);
    strcat(t, name);
    rlen = rpos = 0;
    fd = open(t, O_RDONLY | O_BINARY);
    return fd >= 0;
}

/* Octet suivant, ou -1 */
static int next(void)
{
    if (rpos == rlen) {
        rlen = read(fd, rbuf, sizeof(rbuf));
        rpos = 0;
        if (rlen <= 0) {
            rlen = 0;
            return -1;
        }
    }
    return (unsigned char)rbuf[rpos++];
}

/* Enleve les blancs de la fin de s */
static void rtrim(char *s)
{
    int n = strlen(s);

    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t')) n--;
    s[n] = 0;
}

/* Reglage suivant ; rend 0, et ferme le fichier, quand il n'y en a plus */
int cfg_next(char **name, char **val)
{
    char *p, *v;
    int c, n;

    for (;;) {
        n = 0;
        while ((c = next()) != -1 && c != '\n' && c != 0x1A)
            if (c != '\r' && n < LINEMAX - 1) line[n++] = (char)c;
        line[n] = 0;
        if (n == 0 && c != '\n') {
            close(fd);
            fd = -1;
            return 0;
        }
        for (p = line; *p == ' ' || *p == '\t'; p++)
            ;
        if (*p == '#' || *p == ';' || (v = strchr(p, '=')) == 0) continue;
        *v++ = 0;
        rtrim(p);
        while (*v == ' ' || *v == '\t') v++;
        rtrim(v);
        n = strlen(v);
        if (n > 1 && v[0] == '"' && v[n - 1] == '"') {
            v[n - 1] = 0;
            v++;
        }
        *name = p;
        *val = v;
        return 1;
    }
}

/* Cherche le reglage name dans CODE.CFG, sans tenir compte de la casse ;
   rend 0 s'il est absent. val recoit au plus max - 1 caracteres. */
int cfg_get(char *name, char *val, int max)
{
    char *k, *v, *p, *q;
    int found = 0;

    if (!cfg_open("CODE.CFG")) return 0;
    while (cfg_next(&k, &v)) {
        for (p = k, q = name; *p && toupper(*p) == toupper(*q); p++, q++)
            ;
        if (!found && !*p && !*q) {
            strncpy(val, v, max - 1);
            val[max - 1] = 0;
            found = 1;
        }
    }
    return found;
}
