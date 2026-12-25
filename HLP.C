/*
 * HLP.C - Fiche d'aide d'un message d'erreur, lue dans l'aide de Microsoft
 *
 * Microsoft C et MASM sont livres avec des fichiers .HLP (QuickHelp). Chaque
 * message y a sa fiche, dont le nom est son code : C4136 dans CL.HLP, A2008
 * dans ML.HLP, L2029 ou U1073 dans UTILERR.HLP. On cherche ces fichiers dans
 * les repertoires de la variable HELPFILES, sinon dans le repertoire HELP
 * voisin de celui de CL.EXE. Sans eux, il n'y a pas d'aide, c'est tout.
 *
 * Un fichier .HLP contient, a des endroits donnes par son en-tete :
 *   - la position de chaque fiche ;
 *   - les noms, puis pour chaque nom le numero de sa fiche ;
 *   - un dictionnaire de mots, et un arbre de Huffman ;
 *   - les fiches, compressees deux fois : les mots frequents sont remplaces
 *     par leur numero, puis les octets par des suites de bits.
 * Seule la fiche demandee est decompressee, dans un bloc DOS reserve le
 * temps de la boite.
 */

#include <fcntl.h>
#include <io.h>
#include <dos.h>
#include <stdlib.h>
#include <string.h>
#include "code.h"

#define DMAX    12288u              /* dictionnaire */
#define HMAX    2048u               /* arbre */
#define TMAX    6144u               /* fiche decompressee */
#define LMAX    64                  /* lignes d'une fiche */

static int fd;
static unsigned char buf[256];      /* lecture du fichier */
static int bn, bi;
static int bits, nbit;              /* bits qui restent a lire */

static unsigned char far *dict;
static unsigned far *tree;
static unsigned char far *text;
static unsigned dsize, hsize;

static unsigned lines[LMAX];        /* debut de chaque ligne dans text */
static int nl, indent;
static char title[64];

static void at(long p)
{
    lseek(fd, p, 0);
    bn = bi = nbit = 0;
}

/* Octet suivant du fichier, -1 a la fin */
static int next(void)
{
    if (bi == bn) {
        bn = read(fd, (char *)buf, sizeof(buf));
        bi = 0;
        if (bn <= 0) {
            bn = 0;
            return -1;
        }
    }
    return buf[bi++];
}

static unsigned next2(void)
{
    unsigned a = next() & 255;

    return a | ((unsigned)(next() & 255) << 8);
}

static long next4(void)
{
    unsigned long a = next2();

    return (long)(a | ((unsigned long)next2() << 16));
}

/* Octet suivant de la fiche : on descend dans l'arbre, un bit a la fois */
static int huff(void)
{
    unsigned n = 0, v;

    if (!hsize) return next();
    while (((v = tree[n]) & 0x8000u) == 0) {
        if (!nbit) {
            if ((bits = next()) < 0) return -1;
            nbit = 8;
        }
        nbit--;
        n = (bits >> nbit) & 1 ? n + 1 : v / 2;
        if (n >= hsize / 2) return -1;
    }
    return v & 255;
}

/* Decompresse la fiche qui commence en pos ; rend sa taille, 0 : echec */
static unsigned expand(long pos)
{
    unsigned size, n = 0, d;
    int c, k, i;

    at(pos);
    size = next2();
    if (size > TMAX) return 0;
    while (n < size) {
        if ((c = huff()) < 0) return 0;
        if (c < 0x10 || c > 0x1A) {
            text[n++] = (unsigned char)c;
            continue;
        }
        if ((k = huff()) < 0) return 0;
        if (c <= 0x17) {                /* mot du dictionnaire */
            for (i = (c & 3) << 8 | k, d = 0; i > 0 && d < dsize; i--)
                d += dict[d] + 1;
            if (d >= dsize) return 0;
            for (i = 1; i <= (int)dict[d] && n < size; i++) text[n++] = dict[d + i];
            if (c & 4 && n < size) text[n++] = ' ';
        } else if (c == 0x1A)           /* k tel quel */
            text[n++] = (unsigned char)k;
        else {                          /* k espaces, ou un octet repete */
            if (c == 0x18)
                c = ' ';
            else {
                c = k;
                k = huff();
            }
            for (; k > 0 && n < size; k--) text[n++] = (unsigned char)c;
        }
    }
    return size;
}

/*
 * Cherche les lignes de la fiche. Chacune est precedee de sa longueur, et
 * suivie de ses attributs, dont on ne fait rien. Le texte utile vient apres
 * un trait ; sa premiere ligne sert de titre.
 */
static void split(unsigned size)
{
    unsigned p, q;
    int i, k, n, on = 0;

    nl = 0;
    indent = 99;
    title[0] = 0;
    for (p = 0; p < size && text[p]; ) {
        n = text[p] - 1;
        q = p + 1;
        for (k = 0; k < n && text[q + k] == ' '; k++)
            ;
        if (!on)
            on = n > 0 && text[q] == 0xC4;
        else if (!title[0]) {
            for (i = 0; k < n && i < sizeof(title) - 1; i++, k++)
                title[i] = text[q + k];
            title[i] = 0;
        } else if (n - k == 3 && text[q + k + 1] == 4)
            ;                           /* ornement de la fin : -\x04- */
        else if ((k < n || nl) && nl < LMAX) {
            lines[nl++] = p;
            if (k < n && k < indent) indent = k;
        }
        p = q + n;
        p += text[p];
    }
    for (; nl > 0; nl--) {              /* sans les lignes vides de la fin */
        p = lines[nl - 1];
        for (k = 1; k < (int)text[p] && text[p + k] == ' '; k++)
            ;
        if (k < (int)text[p]) break;
    }
}

static char *line(int i)
{
    static char t[SCOLS + 1];
    unsigned p = lines[i];
    int k, n = text[p] - 1 - indent;

    for (k = 0; k < n && k < SCOLS; k++) t[k] = text[p + 1 + indent + k];
    t[k] = 0;
    return t;
}

/* Fiche code du fichier path. Rend 1 ; 0 : elle n'y est pas ; -1 : ce
   n'est pas un fichier d'aide */
static int load(char *path, char *code)
{
    long index, names, map, words, huf, first;
    unsigned nc, i;
    int c, k, r = -1;

    fd = open(path, O_RDONLY | O_BINARY);
    if (fd < 0) return -1;
    at(0L);
    if (next2() != 0x4E4C || next2() != 2) goto end;    /* "LN", version 2 */
    r = 0;
    at(10L);
    nc = next2();
    at(34L);
    index = next4();
    names = next4();
    map = next4();
    words = next4();
    huf = next4();
    first = next4();
    if (!huf) huf = first;
    if (!words) words = huf;
    dsize = (unsigned)(huf - words);
    hsize = (unsigned)(first - huf);
    if (huf - words > (long)DMAX || first - huf > (long)HMAX) goto end;

    at(names);
    for (i = 0; i < nc; i++) {
        for (k = 0; (c = next()) > 0; )
            if (k >= 0) k = c == code[k] ? k + 1 : -1;
        if (c < 0) goto end;
        if (k > 0 && !code[k]) break;
    }
    if (i == nc) goto end;
    at(map + 2L * i);
    i = next2();
    at(words);
    for (k = 0; k < (int)dsize; k++) dict[k] = (unsigned char)next();
    for (k = 0; k < (int)(hsize / 2); k++) tree[k] = next2();
    at(index + 4L * i);
    first = next4();
    if ((i = expand(first)) == 0) goto end;
    split(i);
    r = nl > 0;
end:
    close(fd);
    return r;
}

/* Cherche la fiche dans chaque repertoire. Rend 1, 0 : pas de fiche,
   -1 : pas de fichier d'aide */
static int find(char *code)
{
    char t[96], *s, *p, *name;
    int n, k, r = -1;

    name = *code == 'C' ? "CL.HLP" : *code == 'A' ? "ML.HLP" : "UTILERR.HLP";
    s = getenv("HELPFILES");
    if (!s) {
        if ((p = searchpath("CL.EXE")) == 0) return -1;
        strcpy(t, p);
        for (n = strlen(t), k = 0; n > 0; n--)      /* C:\C600\BIN\CL.EXE */
            if (t[n - 1] == '\\' && ++k == 2) break;
        strcpy(t + n, "HELP\\");
        strcat(t, name);
        return load(t, code);
    }
    while (*s) {                    /* C:\MASM\HELP\*.HLP;C:\C600\HELP\*.HLP */
        for (n = k = 0; *s && *s != ';'; s++)
            if (n < 80) {
                t[n++] = *s;
                if (*s == '\\' || *s == ':') k = n;
            }
        if (*s) s++;
        t[n] = 0;
        if (strchr(t, '.') == 0 && strchr(t, '*') == 0 && k < n) {
            t[n++] = '\\';          /* un repertoire */
            k = n;
        }
        strcpy(t + k, name);
        if ((k = load(t, code)) == 1) return 1;
        if (k == 0) r = 0;
    }
    return r;
}

/* Montre la fiche de code (C4136). Rend 1 ; 0 : elle n'existe pas ; -1 :
   pas de fichiers d'aide ; -2 : memoire insuffisante */
int hlp_box(char *code)
{
    struct dlg d;
    struct dctl c[2];
    unsigned seg;
    int i, k, r;

    if (allocmem((DMAX + HMAX + TMAX) >> 4, &seg) != -1) return -2;
    dict = (unsigned char far *)MK_FP(seg, 0);
    tree = (unsigned far *)MK_FP(seg, DMAX);
    text = (unsigned char far *)MK_FP(seg, DMAX + HMAX);
    r = find(code);
    if (r == 1) {
        memset(&d, 0, sizeof(d));
        memset(c, 0, sizeof(c));
        d.w = strlen(title) + 8;
        for (i = 0; i < nl; i++) {
            k = strlen(line(i)) + 9;
            if (k > d.w) d.w = k;
        }
        if (d.w < 40) d.w = 40;
        if (d.w > SCOLS - 2) d.w = SCOLS - 2;
        c[0].type = DC_LIST;
        c[0].row = 1;
        c[0].col = 2;
        c[0].w = d.w - 4;
        c[0].h = nl + 2 < SROWS - 8 ? nl + 2 : SROWS - 8;
        if (c[0].h < 5) c[0].h = 5;     /* place de la barre */
        c[0].n = nl;
        c[0].cols = 1;
        c[0].ro = 1;
        c[0].get = line;
        c[1].type = DC_BTN;
        c[1].text = T(T_OK);
        d.title = title;
        d.sep = c[0].h + 1;
        d.h = d.sep + 3;
        d.c = c;
        d.nc = 2;
        d.def = d.cancel = 1;
        dlg_run(&d);
    }
    freemem(seg);
    return r;
}
