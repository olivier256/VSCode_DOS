/*
 * DOC.C - Commentaire de la fonction sous le curseur
 *
 * doc_at() rend "nom : resume" pour la barre d'etat. Le resume vient du
 * commentaire place juste au-dessus de la fonction : le @brief de
 * Doxygen s'il y en a un, sinon la premiere phrase. Pour un prototype,
 * un commentaire en fin de ligne convient aussi.
 *
 * On cherche dans le document, puis dans les fichiers qu'il inclut avec
 * des guillemets (et ceux que ces fichiers incluent). Si l'un d'eux declare
 * la fonction sans la commenter, on va voir le .C du meme nom, puis les
 * autres .C du repertoire. Une fonction que personne ne declare (printf)
 * n'est pas cherchee si loin. feed() recoit le
 * texte caractere par caractere, sans savoir d'ou il vient. Il ne
 * cherche pas a comprendre le C : une fonction est un nom suivi d'une
 * parenthese, hors de toute accolade.
 *
 * doc_funcs() parcourt le document de la meme facon, et releve toutes les
 * fonctions qui y sont definies.
 *
 * Une touche interrompt la recherche. Le dernier resultat est garde
 * tant que le texte ne change pas (buf_gen).
 */

#include <io.h>
#include <dir.h>
#include <fcntl.h>
#include <string.h>
#include "code.h"

#define NMAX    32                  /* nom de fonction, zero final compris */
#define SMAX    64                  /* resume */
#define DOCW    57                  /* place dans la barre d'etat */
#define IMAX    240                 /* noms des fichiers inclus */
#define RBUF    512

/* Dernier resultat */
static char dname[NMAX] = "";
static char dtext[DOCW + 1];
static unsigned long dgen;

/* ---------------------------------------------- resume d'un commentaire */

static char sum[SMAX];
static int slen;
static int dox;                     /* commentaire Doxygen */
static int nc;                      /* caracteres lus, jusqu'a 2 */
static int lead;                    /* en debut de ligne : blancs, traits */
static int run, runc;               /* suite de traits en cours */
static int spc;                     /* un blanc attend d'etre ecrit */
static int full;                    /* resume termine */
static int brief;                   /* c'est celui d'un @brief */
static int banner;                  /* titre de section : "---- ecran ----" */
static int notfn;                   /* @file... : ne decrit pas une fonction */
static char cmd[8];                 /* commande @xxx ou \xxx en cours */
static int cn;                      /* ...sa longueur, ou -1 */

static void com_start(void)
{
    slen = dox = nc = run = spc = full = brief = banner = notfn = 0;
    lead = 1;
    cn = -1;
}

static void put(int c)
{
    if (slen < SMAX - 1) sum[slen++] = (char)c;
}

/* Retire l'etoile du bord droit d'un cadre, et les blancs */
static void trim(void)
{
    while (slen && (sum[slen - 1] == '*' || sum[slen - 1] == ' ')) slen--;
}

static void cmd_end(void)
{
    if (cn < 0) return;
    cmd[cn] = 0;
    if (strcmp(cmd, "brief") == 0 || strcmp(cmd, "short") == 0) {
        slen = full = spc = 0;
        brief = 1;
    } else if (strcmp(cmd, "file") == 0 || strcmp(cmd, "defgrou") == 0 ||
               strcmp(cmd, "mainpag") == 0)
        notfn = 1;
    else if (cn > 1 && strcmp(cmd, "ref") != 0)
        full = 1;                   /* @param, @return... */
    cn = -1;                        /* @p, @c... : mise en forme, ignoree */
}

static void com_ch(int c)
{
    if (nc < 2 && ++nc) {
        if (nc == 1) dox = c == '*' || c == '!';
        else if (c == '*') dox = 0;                 /* trait d'etoiles */
    }
    if (cn >= 0) {
        if (c >= 'a' && c <= 'z') {
            if (cn < 7) cmd[cn++] = (char)c;
            return;
        }
        cmd_end();
    }
    if (c == '\n') {
        if (lead && slen) full = 1;                 /* fin du paragraphe */
        if (!full) trim();
        lead = spc = 1;
        run = 0;
        return;
    }
    if (c == ' ' || c == '\t') {
        if (lead && run < 4) run = 0;
        spc = 1;
        return;
    }
    if (lead) {
        if (strchr("*-=#/!<", c)) {
            if (run < 4) run = c == runc ? run + 1 : 1;
            runc = c;
            return;
        }
        lead = 0;
        if (run >= 4) banner = 1;
        if (run == 1 && (runc == '-' || runc == '#')) {     /* "-1 si..." */
            if (slen && !full) put(' ');
            if (!full) put(runc);
            spc = 0;
        }
        if ((c == '@' || c == '\\')) {
            cn = 0;
            return;
        }
    } else if (spc && (c == '@' || c == '\\')) {
        cn = 0;
        return;
    }
    if (full) return;
    if (spc && slen) {
        if (!brief && sum[slen - 1] == '.') {       /* fin de la phrase */
            full = 1;
            return;
        }
        put(' ');
    }
    spc = 0;
    put(c);
}

/* ------------------------------------------------- lecture d'un source */

#define M_CODE  0
#define M_COM   1
#define M_LCOM  2
#define M_STR   3
#define M_CHR   4
#define M_PRE   5                   /* directive # */

static char *want;                  /* fonction cherchee */
static char res[SMAX];              /* resume trouve */
static char inc[IMAX];              /* fichiers inclus : noms a la suite */
static int  ninc;                   /* ...octets occupes */
static int  decl;                   /* prototype vu */
static int  defd;                   /* definition vue */

static int mode, back;              /* back : mode apres le commentaire */
static int prev, esc, star;
static int use;                     /* le commentaire en cours nous interesse */
static int depth, paren;
static int col0;                    /* premiere colonne */
static int lcode;                   /* du code precede, sur cette ligne */
static int init;                    /* apres un = */
static int astr;                    /* apres une chaine : extern "C" { */
static int have;                    /* sum decrit ce qui va suivre */
static int fresh, gap;              /* rien depuis le commentaire que gap
                                       fins de ligne */
static int lc;                      /* c'etait un commentaire // */
static char w[NMAX];                /* mot en cours */
static int wn, hit;                 /* hit : le dernier mot est want */
static int wait;                    /* fonction vue : 1 jusqu'a { ou ;
                                       2 jusqu'a la fin de la ligne */
static int kr;                      /* du texte entre f(a, b) et { : des
                                       parametres a l'ancienne */
/* Pour doc_funcs, au lieu de want : */
static void (*all)(char *name, pos_t p, pos_t line) = 0;
static pos_t at, ln;                /* position et ligne en cours */
static pos_t wat, wln;              /* ...du dernier mot */
static char fnm[NMAX];              /* fonction vue, avant son { */
static pos_t fat, fln;

static char pl[NMAX * 2];           /* debut d'une directive */
static int pn;

static void src_start(void)
{
    mode = back = prev = esc = star = use = depth = paren = lcode = init = 0;
    astr = have = fresh = gap = lc = wn = hit = wait = pn = kr = 0;
    col0 = 1;
}

static void take(void)
{
    memcpy(res, sum, slen);
    res[slen] = 0;
}

/* Fin d'un commentaire ; rend 1 si on a trouve */
static int com_end(void)
{
    if (!use) return 0;
    cmd_end();
    trim();
    have = slen > 0 && !banner && !notfn;
    fresh = 1;
    gap = 0;
    if (wait == 2 && have) {
        take();
        return 1;
    }
    return 0;
}

/* #include "nom" : ajoute nom a la liste */
static void directive(void)
{
    char *p = pl + 1, *q;
    int n;

    pl[pn] = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (strncmp(p, "include", 7) != 0) return;
    for (p += 7; *p == ' ' || *p == '\t'; p++)
        ;
    if (*p++ != '"' || (q = strchr(p, '"')) == 0) return;
    *q = 0;
    for (n = 0; n < ninc; n += strlen(inc + n) + 1)
        if (stricmp(inc + n, p) == 0) return;
    n = strlen(p) + 1;
    if (ninc + n > IMAX) return;
    strcpy(inc + ninc, p);
    ninc += n;
}

/* Un caractere de code ; rend 1 si on a trouve */
static int code(int c)
{
    if (c == '\n') {
        lcode = 0;
        gap++;
        if (wait == 2) {
            wait = 0;
            return res[0] != 0;
        }
        return 0;
    }
    if (c == ' ' || c == '\t' || c == '/') return 0;
    if (c == '#' && !lcode) {
        mode = M_PRE;
        pn = have = 0;
        return 0;
    }
    lcode = 1;
    if (fresh) {                    /* un commentaire isole par une ligne */
        if (gap > 1 && !dox) have = 0;          /* vide est un titre */
        fresh = 0;
    }
    if (syn_isid(c)) {
        hit = 0;
        if (wait && !paren) kr = 1;
        return 0;
    }
    switch (c) {
    case '"':
        mode = M_STR;
        break;
    case '\'':
        mode = M_CHR;
        break;
    case '{':
        if (astr) break;            /* extern "C" { */
        depth = col0 ? 1 : depth + 1;
        have = 0;
        if (wait) {
            if (all) all(fnm, fat, fln);
            defd = 1;
            wait = 0;
            if (res[0]) return 1;
        }
        break;
    case '}':
        if (col0 || depth == 0) depth = paren = 0;
        else depth--;
        have = init = 0;
        break;
    case '(':
        if (depth) break;
        if (all) {
            if (hit && !paren && !init && (!wait || kr)) {
                wait = 1;
                kr = 0;
                strcpy(fnm, w);
                fat = wat;
                fln = wln;
            }
        } else if (hit && !paren && !init && !wait) {
            wait = 1;
            res[0] = 0;
            if (have) {
                take();
                if (dox) return 1;
            }
        }
        paren++;
        break;
    case ')':
        if (!depth && paren) paren--;
        break;
    case '=':
        if (!depth && !paren) init = 1;
        break;
    case ';':
        if (depth || paren) break;
        have = init = 0;
        if (all) {
            if (!kr) wait = 0;
        } else if (wait) {
            decl = 1;
            wait = 2;
        }
        break;
    }
    hit = astr = 0;
    return 0;
}

/* Un caractere du source ; rend 1 si res contient le resume cherche */
static int feed(int c)
{
    int r = 0;

    switch (mode) {
    case M_CODE:
    case M_PRE:
        if (prev == '/' && (c == '*' || c == '/')) {
            back = mode;
            mode = c == '*' ? M_COM : M_LCOM;
            use = back == M_CODE && !depth && !paren && (!lcode || wait == 2);
            if (use) {              /* des // qui se suivent n'en font qu'un */
                if (mode == M_LCOM && lc && fresh && gap == 1) com_ch('\n');
                else com_start();
                lc = mode == M_LCOM;
            }
            star = wn = 0;
            c = 0;
            break;
        }
        if (mode == M_PRE) {
            if (c == '\n' && prev != '\\') {
                directive();
                mode = M_CODE;
                lcode = 0;
            } else if (pn < sizeof(pl) - 1)
                pl[pn++] = (char)c;
            break;
        }
        if (syn_isid(c)) {
            if (wn == 0) {
                code(c);
                wat = at;
                wln = ln;
            }
            if (wn < NMAX) w[wn++] = (char)c;
            break;
        }
        if (wn) {
            if (all) {              /* un nom trop long est coupe */
                w[wn < NMAX ? wn : NMAX - 1] = 0;
                hit = (w[0] < '0' || w[0] > '9') && !syn_iskw(w);
            } else
                hit = wn < NMAX && want[wn] == 0 && memcmp(w, want, wn) == 0;
            wn = 0;
        }
        r = code(c);
        if (mode == M_PRE) pl[pn++] = '#';
        break;

    case M_COM:
        if (star && c == '/') {
            mode = back;
            r = com_end();
            c = 0;
            break;
        }
        if (use) {                  /* une etoile attend : est-ce la fin ? */
            if (star) com_ch('*');
            if (c != '*') com_ch(c);
        }
        star = c == '*';
        break;

    case M_LCOM:
        if (c == '\n') {
            mode = back;
            r = com_end();
            prev = 0;
            return r ? r : feed(c);
        }
        if (use) com_ch(c);
        break;

    case M_STR:
    case M_CHR:
        if (esc)
            esc = 0;
        else if (c == '\\')
            esc = 1;
        else if (c == '\n' || c == (mode == M_STR ? '"' : '\'')) {
            astr = mode == M_STR;
            mode = M_CODE;
        }
        break;
    }
    prev = c;
    col0 = c == '\n';
    return r;
}

/* ------------------------------------------------------------ recherche */

#define R_NO    0
#define R_YES   1
#define R_KEY   2                   /* une touche attend : abandon */

static int in_text(void)
{
    unsigned char far *s = 0;
    unsigned n = 0;
    pos_t p, L = BLEN();

    src_start();
    for (p = 0; p < L; p++) {
        if (n == 0) s = buf_span(p, &n);
        if (feed(*s++)) return R_YES;
        n--;
        if (((int)p & 1023) == 0 && kbd_pending()) return R_KEY;
    }
    return wait && res[0] ? R_YES : R_NO;
}

/* Appelle found pour chaque fonction definie dans le document : nom,
   position du nom, ligne (1 : la premiere) */
void doc_funcs(void (*found)(char *name, pos_t p, pos_t line))
{
    unsigned char far *s = 0;
    unsigned n = 0;
    pos_t L = BLEN();
    int c;

    src_start();
    all = found;
    ln = 1;
    for (at = 0; at < L; at++) {
        if (n == 0) s = buf_span(at, &n);
        c = *s++;
        feed(c);
        if (c == '\n') ln++;
        n--;
    }
    all = 0;
}

static int in_file(char *path)
{
    char b[RBUF];
    int fd, i, n, r = R_NO;

    fd = open(path, O_RDONLY | O_BINARY);
    if (fd < 0) return R_NO;
    src_start();
    while (r == R_NO && (n = read(fd, b, RBUF)) > 0) {
        for (i = 0; i < n && b[i] != 0x1A; i++)
            if (b[i] != '\r' && feed((unsigned char)b[i])) {
                r = R_YES;
                break;
            }
        if (r == R_NO && kbd_pending()) r = R_KEY;
    }
    close(fd);
    return r == R_NO && wait && res[0] ? R_YES : r;
}

static int search(char *name, char *fname)
{
    char path[160], from[160], *p;      /* from : fichier du prototype */
    struct ffblk f;
    int i, k, r;

    want = name;
    ninc = decl = defd = 0;
    res[0] = from[0] = 0;
    r = in_text();
    for (k = 0, p = fname; *p; p++)
        if (*p == '\\' || *p == '/' || *p == ':') k = (int)(p - fname) + 1;
    memcpy(path, fname, k);
    for (i = 0; r == R_NO && i < ninc; i += strlen(inc + i) + 1) {
        p = inc + i;
        if (*p == '\\' || *p == '/' || (*p && p[1] == ':'))
            strcpy(path, p);
        else {
            memcpy(path, fname, k);
            strcpy(path + k, p);
        }
        res[0] = 0;
        r = in_file(path);
        if (decl && !from[0]) strcpy(from, path);
    }
    if (r != R_NO || !decl || defd) return r;

    /* GLIDE.H : on commence par GLIDE.C */
    for (p = from + strlen(from); p > from && *p != '.' && *p != '\\'; p--)
        ;
    if (*p == '.') {
        strcpy(p, ".C");
        res[0] = 0;
        r = in_file(from);
    }
    memcpy(path, fname, k);
    strcpy(path + k, "*.C");
    for (i = findfirst(path, &f, 0); r == R_NO && i == 0; i = findnext(&f)) {
        strcpy(path + k, f.ff_name);
        if (stricmp(path, fname) == 0 || stricmp(path, from) == 0) continue;
        res[0] = 0;
        r = in_file(path);
    }
    return r;
}

/*
 * Texte a montrer pour la fonction dont le nom est sous p, ou 0. Un
 * appel de fonction a une parenthese : sans elle, on ne cherche pas.
 * find = 0 : seulement si on a deja la reponse.
 */
char *doc_at(pos_t p, char *fname, int find)
{
    char nm[NMAX];
    pos_t L = BLEN();
    int n = 0, c = 0, k;

    if (p >= L || !syn_isid(buf_at(p))) return 0;
    while (p > 0 && syn_isid(buf_at(p - 1)))
        if (p--, ++n >= NMAX) return 0;
    for (n = 0; p < L && syn_isid(c = buf_at(p)); p++) {
        if (n == NMAX - 1) return 0;
        nm[n++] = (char)c;
    }
    nm[n] = 0;
    while (p < L && ((c = buf_at(p)) == ' ' || c == '\t')) p++;
    if (p >= L || c != '(' || syn_iskw(nm) || !syn_isc(fname)) return 0;

    if (dgen != buf_gen || strcmp(nm, dname) != 0) {
        if (!find) return 0;
        k = search(nm, fname);
        if (k == R_KEY) return 0;           /* on recommencera */
        dgen = buf_gen;
        strcpy(dname, nm);
        dtext[0] = 0;
        if (k == R_YES) {
            strcpy(dtext, nm);
            strcat(dtext, " : ");
            n += 3;
            k = strlen(res);
            if (n + k > DOCW || k == SMAX - 1) {
                k = DOCW - 3 - n;
                while (k > 0 && res[k - 1] == ' ') k--;
                strcpy(res + k, "...");
            }
            strcpy(dtext + n, res);
        }
    }
    return dtext[0] ? dtext : (char *)0;
}
