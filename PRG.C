/*
 * PRG.C - Compiler et executer le programme en cours d'edition
 *
 * prg_build() choisit quoi lancer dans le repertoire du document :
 *   MAKE.BAT, sinon MAKE ou NMAKE s'il y a un MAKEFILE, sinon TCC ou CL
 *   sur le .C.
 * prg_run() lance le .EXE du meme nom que le document ; s'il n'existe
 * pas et qu'il y a un MAKE.BAT ou un MAKEFILE, le .EXE le plus recent.
 * prg_term() ouvre le terminal dans ce repertoire.
 * prg_split() et prg_parse() reconnaissent les messages d'erreur de TCC, TLINK, TASM et MAKE,
 * et ceux des outils Microsoft (CL, LINK, MASM, NMAKE).
 */

#include <ctype.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "code.h"

#define PLEN 80

static char dir[PLEN] = "";             /* repertoire de la compilation */
static char base[14];                   /* nom du document, sans chemin */

/* Separe le nom complet du document en repertoire et nom */
static void split(char *fname)
{
    char *p, *b = fname;
    int n;

    for (p = fname; *p; p++)
        if (*p == '\\' || *p == ':') b = p + 1;
    n = (int)(b - fname);
    strncpy(dir, fname, n);
    dir[n] = 0;
    if (n > 3) dir[n - 1] = 0;          /* sans \ final, sauf la racine */
    strncpy(base, b, 13);
    base[13] = 0;
}

/* base, avec une autre extension */
static void with_ext(char *ext, char *out)
{
    char *p;

    strcpy(out, base);
    p = strchr(out, '.');
    if (p) *p = 0;
    strcat(out, ext);
}

/* Date et heure d'un fichier du repertoire courant, 0 s'il n'existe pas */
static unsigned long stamp(char *name)
{
    struct ffblk f;

    if (findfirst(name, &f, 0) != 0) return 0;
    return ((unsigned long)(unsigned)f.ff_fdate << 16) | (unsigned)f.ff_ftime;
}

/* 2 : MAKE.BAT, 1 : MAKEFILE, 0 : ni l'un ni l'autre */
static int has_make(void)
{
    return stamp("MAKE.BAT") ? 2 : stamp("MAKEFILE") ? 1 : 0;
}

/* a, sauf si le PATH n'a que b */
static char *pick(char *a, char *b)
{
    char t[14];

    strcpy(t, a);
    strcat(t, ".EXE");
    if (searchpath(t)) return a;
    strcpy(t, b);
    strcat(t, ".EXE");
    return searchpath(t) ? b : a;
}

/*
 * MAKE (Borland) ou NMAKE (Microsoft) ? Ils ne lisent pas les memes
 * fichiers. Le premier outil nomme dans MAKEFILE decide : cl ou nmake d'un
 * cote, tcc ou bcc de l'autre. Dans un commentaire, seul nmake compte :
 * "# nmake" suffit donc a l'imposer. Sinon, celui qui est dans le PATH.
 *
 * NMK est prefere a NMAKE : il ne le garde pas en memoire pendant que CL
 * travaille, et CL manque vite de place sous CODE.
 */
static char *which_make(void)
{
    char b[256], w[6];
    char *r = 0;
    int fd, n, i, k = 0, com = 0;

    fd = open("MAKEFILE", O_RDONLY | O_BINARY);
    if (fd < 0) return "MAKE";
    while (!r && (n = read(fd, b, sizeof(b))) > 0)
        for (i = 0; i < n && !r; i++) {
            if (isalnum((unsigned char)b[i]) || b[i] == '_') {
                if (k < 6) w[k++] = (char)tolower(b[i]);
                continue;
            }
            if (k < 6) {
                w[k] = 0;
                if (strcmp(w, "nmake") == 0 || strcmp(w, "nmk") == 0 ||
                        (!com && strcmp(w, "cl") == 0))
                    r = "NMAKE";
                if (!com && (strcmp(w, "tcc") == 0 || strcmp(w, "bcc") == 0))
                    r = "MAKE";
            }
            k = 0;
            if (b[i] == '#') com = 1;
            if (b[i] == '\n') com = 0;
        }
    close(fd);
    if (!r) r = pick("MAKE", "NMAKE");
    if (r[0] == 'N' && (searchpath("NMK.COM") || searchpath("NMK.EXE")))
        r = "NMK";
    return r;
}

/*
 * Compile ; les messages vont dans le panneau Sortie. Rend 1 si tout va
 * bien. how = B_LAZY (avant une execution) : ne pas recompiler si le .EXE
 * est deja plus recent que le .C ; MAKE, lui, sait le voir tout seul.
 * how = B_ALL : tout recompiler. NMAKE a pour cela l'option /a, et MAKE
 * l'option -B (mais pas la version 2.0, celle de Turbo C 2.0, qui la
 * refuse). MAKE.BAT recoit /a dans %1, et en fait ce qu'il veut.
 */
int prg_build(char *fname, int how)
{
    char t[16], line[OUTW];
    char *mp;
    int r, mk, i, k, ne = 0, nw = 0, first = -1;
    unsigned long te;

    split(fname);
    out_clear();
    if (!exe_enter(dir)) {
        out_puts(T(T_EDIR));
        out_puts(dir);
        return 0;
    }
    mk = has_make();
    if (mk == 2)
        r = exe_window("MAKE.BAT", how == B_ALL ? "/a" : (char *)0, 1, 0);
    else if (mk == 1) {
        mp = which_make();
        r = exe_window(mp, how != B_ALL ? (char *)0 :
                           mp[0] == 'N' ? "/a" : "-B", 0, 0);
    } else {
        with_ext(".C", t);
        if (strcmp(t, base) != 0) {
            out_puts(T(T_NOBUILD));
            exe_leave();
            return 0;
        }
        with_ext(".EXE", t);
        te = stamp(t);
        if (how == B_LAZY && te && te >= stamp(base)) {
            exe_leave();
            return 1;
        }
        r = exe_window(pick("TCC", "CL"), base, 0, 0);
    }

    for (i = 0; i < out_count(); i++) {
        out_line(i, line);
        k = prg_parse(line, (char *)0, (pos_t *)0);
        if (k == 2) ne++;
        if (k == 1) nw++;
        if (k && first < 0) first = i;
        if (k == 2 && ne == 1) first = i;
    }
    if (!mk && r != -1 && (ne || r != 0) && stamp(t) >= stamp(base))
        remove(t);                  /* TLINK cree le .EXE meme s'il manque des
                                       fonctions : l'executer planterait */
    exe_leave();
    prob_scan(dir, !ne && r == 0);
    ne = prob_kind(2);                  /* avec ceux des fichiers qui n'ont */
    nw = prob_kind(1);                  /* pas ete recompiles */
    out_puts(T(ne || r != 0 ? T_BUILDKO : T_BUILDOK));
    if (ne || nw) {
        out_puts(" : ");
        utos((unsigned long)ne, t);
        out_puts(t);
        out_puts(T(T_NERRS));
        utos((unsigned long)nw, t);
        out_puts(t);
        out_puts(T(T_NWARNS));
    }
    out_select(first >= 0 ? first : out_count() - 1);
    return ne == 0 && r == 0;
}

/* Execute le programme ; suppose que prg_build() vient de passer */
void prg_run(char *fname)
{
    struct ffblk f;
    char t[16];
    unsigned long d, best = 0;
    int r;

    split(fname);
    out_clear();
    if (!exe_enter(dir)) return;
    with_ext(".EXE", t);
    if (!stamp(t)) {
        t[0] = 0;
        if (has_make())
            for (r = findfirst("*.EXE", &f, 0); r == 0; r = findnext(&f)) {
                d = ((unsigned long)(unsigned)f.ff_fdate << 16) | (unsigned)f.ff_ftime;
                if (d >= best) {
                    best = d;
                    strcpy(t, f.ff_name);
                }
            }
    }
    if (!t[0])
        out_puts(T(T_NOEXE));
    else {
        out_puts("> ");
        out_puts(t);
        out_putc('\n');
        r = exe_window(t, (char *)0, 0, 1);
        if (r != -1) {
            out_puts(T(T_RETCODE));
            utos((unsigned long)(unsigned)r, t);
            out_puts(t);
        }
    }
    exe_leave();
    out_select(out_count() - 1);
}

/* Mot w au debut de s, quelle que soit la casse : ce qui suit, ou 0 */
static char *word(char *s, char *w)
{
    for (; *w; s++, w++)
        if ((*s | 0x20) != *w) return 0;
    return s;
}

/*
 * Message Microsoft : "error" ou "warning", puis un code (C2065, L2029...).
 * Rend 0, 1 ou 2 comme prg_parse(). U1077, ou NMAKE repete que CL a
 * echoue, ne compte pas. ecode : le code dans s.
 */
static char *ecode;

static int ms_error(char *s)
{
    char *p, *q;
    int i, k;

    for (p = s; *p; p++) {
        if (p > s && p[-1] != ' ') continue;
        k = 2;
        if ((q = word(p, "error")) == 0) {
            k = 1;
            if ((q = word(p, "warning")) == 0) continue;
        }
        if (*q++ != ' ' || !isupper((unsigned char)*q)) continue;
        for (i = 1; i < 5 && isdigit((unsigned char)q[i]); i++)
            ;
        if (i == 5 && !isalnum((unsigned char)q[5])) {
            ecode = q;
            return strncmp(q, "U1077", 5) == 0 ? 0 : k;
        }
    }
    return 0;
}

/*
 * Reconnait une ligne d'erreur :
 *   TCC    Error HELLO.C 12: ...        Warning HELLO.C 12: ...
 *   TASM   **Error** CAP.ASM(12) ...    *Warning* CAP.ASM(12) ...
 *   TLINK  Undefined symbol '_x' in module HELLO
 *   CL     hello.c(12) : error C2065: ...
 *   LINK   HELLO.OBJ(hello.c) : error L2029: ...
 * Rend 0 (rien), 1 (avertissement) ou 2 (erreur), et dans *p ce qui suit
 * le mot "Error" (Borland) ou toute la ligne (Microsoft).
 */
static int kind(char *s, char **p)
{
    int k;

    ecode = 0;
    *p = s;
    if ((k = ms_error(s)) != 0) return k;
    k = 2;
    while (*s == '*') s++;
    if ((*p = word(s, "error")) == 0 && (*p = word(s, "fatal")) == 0) {
        if ((*p = word(s, "warning")) != 0)
            k = 1;
        else {
            if (!word(s, "undefined symbol") && !word(s, "unable to open") &&
                !word(s, "incorrect command line") &&   /* MAKE 2.0 : -B */
                !word(s, "bad command") && !word(s, "commande ou nom"))
                return 0;               /* les deux derniers : COMMAND.COM */
            *p = "";
        }
    }
    if (**p && **p != ' ' && **p != '*' && **p != ':') return 0;
    if (word(*p, " messages:")) return 0;   /* bilan de TASM : "Error messages:
                                               None", ou leur nombre */
    return k;
}

/*
 * Decoupe un message : fichier, ligne (0 : pas d'endroit precis), code
 * (vide chez Borland) et texte. Rend sa nature, comme kind().
 */
int prg_split(char *s, struct prob *q)
{
    char *p, *m = s;
    int k, n = 0;
    pos_t v = 0;

    memset(q, 0, sizeof(*q));
    if ((k = kind(s, &p)) == 0) return 0;
    q->kind = (char)k;
    if (ecode) {
        memcpy(q->code, ecode, 5);
        m = ecode + 5;
    }
    while (*p == '*' || *p == ' ') p++;
    while (*p && *p != ' ' && *p != '(' && n < sizeof(q->file) - 1)
        q->file[n++] = *p++;
    if (*p) p++;
    while (*p >= '0' && *p <= '9') v = v * 10 + (*p++ - '0');
    if (n && v && (*p == ':' || *p == ')')) {
        q->line = v;
        if (!ecode) m = p + 1;
    } else if (!ecode)
        q->file[0] = 0;
    while (*m == ' ' || *m == ':') m++;
    strncpy(q->msg, m, sizeof(q->msg) - 1);
    return k;
}

/* Nom complet du fichier file, d'un message de compilation dans d ; rend 0
   s'il est trop long */
int prg_full(char *d, char *file, char *name)
{
    if (file[1] == ':' || file[0] == '\\')
        fdl_full(file, name);
    else {
        if (strlen(d) + strlen(file) + 2 > PLEN) return 0;
        strcpy(name, d);
        if (name[strlen(name) - 1] != '\\') strcat(name, "\\");
        strcat(name, file);
        fdl_full(name, name);
    }
    return 1;
}

/* Nature de la ligne s. Si name n'est pas nul, y met le nom complet du
   fichier, et dans *line le numero de ligne (0 : pas d'endroit precis) */
int prg_parse(char *s, char *name, pos_t *line)
{
    struct prob q;
    char *p;
    int k;

    if (!name) return kind(s, &p);
    *line = 0;
    k = prg_split(s, &q);
    if (k && q.line && prg_full(dir, q.file, name)) *line = q.line;
    return k;
}

/* Terminal, dans le repertoire du document, ou celui ou on l'avait laisse
   par F6 ou Ctrl+J. Meme resultat que exe_term(). */
int prg_term(char *fname)
{
    static char tdir[PLEN] = "";
    int r, in = 0;

    if (tdir[0]) in = exe_enter(tdir);
    if (!in) {
        if (fname[0]) split(fname);
        else exe_where(dir);
        in = exe_enter(dir);
    }
    r = exe_term();
    tdir[0] = 0;
    if (r > 0) exe_where(tdir);
    if (in) exe_leave();
    return r;
}
