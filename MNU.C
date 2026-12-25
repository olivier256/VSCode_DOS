/*
 * MNU.C - Barre de menus et menus deroulants, facon EDIT
 *
 * La barre occupe la rangee 0. Alt seul (appuye puis relache) ou F10
 * l'active : les lettres d'acces s'allument, Gauche/Droite changent de
 * menu, Entree, Bas ou la lettre d'acces le deroulent. Dans un menu :
 * Haut/Bas choisissent, Entree ou la lettre d'acces executent,
 * Gauche/Droite passent au menu voisin, Echap ou Alt referment tout.
 * Alt+lettre ouvre directement un menu.
 *
 * mnu_run() rend la commande choisie (C_*, voir CODE.H) ; l'editeur
 * l'execute comme si on avait tape son raccourci. Les menus ne savent
 * rien de l'editeur : ils redessinent le fond par ui_paint() et
 * demandent a mnu_enabled() si une commande est disponible (sinon,
 * elle est grisee et ne peut pas etre choisie).
 *
 * Pour changer un menu, il suffit de modifier les tables ci-dessous. Les
 * textes sont dans LOC_xx.C : "libelle\ttouche", ou '&' precede la
 * lettre d'acces. Un element nul est un trait. La place des titres dans
 * la barre et les touches Alt+lettre se deduisent des textes.
 */

#include <string.h>
#include <ctype.h>
#include "code.h"

struct mitem {
    int label;                  /* texte T_* : libelle et touche */
    int help;                   /* texte T_* : aide dans la barre d'etat */
    int cmd;
};

struct menu {
    int  title;                 /* texte T_* */
    struct mitem *it;
    int  n;
    int  col;                   /* colonne dans la barre (calculee) */
};

static struct mitem m_file[] = {
    { T_I_NEW, T_H_NEW, C_NEW },
    { T_I_OPEN, T_H_OPEN, C_OPEN },
    { T_I_SAVE, T_H_SAVE, C_SAVE },
    { T_I_SAVEAS, T_H_SAVEAS, C_SAVEAS },
    { 0, 0, 0 },
    { T_I_QUIT, T_H_QUIT, C_QUIT }
};

static struct mitem m_edit[] = {
    { T_I_UNDO, T_H_UNDO, C_UNDO },
    { T_I_REDO, T_H_REDO, C_REDO },
    { 0, 0, 0 },
    { T_I_CUT, T_H_CUT, C_CUT },
    { T_I_COPY, T_H_COPY, C_COPY },
    { T_I_PASTE, T_H_PASTE, C_PASTE },
    { T_I_CLEAR, T_H_CLEAR, C_CLEAR },
    { 0, 0, 0 },
    { T_I_LUP, T_H_LUP, C_LINEUP },
    { T_I_LDOWN, T_H_LDOWN, C_LINEDOWN },
    { T_I_CUP, T_H_CUP, C_COPYUP },
    { T_I_CDOWN, T_H_CDOWN, C_COPYDOWN },
    { T_I_LDEL, T_H_LDEL, C_DELLINE },
    { 0, 0, 0 },
    { T_I_SELALL, T_H_SELALL, C_SELALL }
};

static struct mitem m_view[] = {
    { T_I_ZOUT, T_H_ZOUT, C_ZOOMOUT },
    { T_I_ZIN, T_H_ZIN, C_ZOOMIN },
    { T_I_STICKY, T_H_STICKY, C_STICKY },
    { 0, 0, 0 },
    { T_I_TERM, T_H_TERM, C_TERM },
    { T_I_PROBS, T_H_PROBS, C_PROBS },
    { T_I_PANEL, T_H_PANEL, C_PANEL },
    { T_I_TOGGLE, T_H_TOGGLE, C_TOGGLE }
};

static struct mitem m_search[] = {
    { T_I_FIND, T_H_FIND, C_FIND },
    { T_I_NEXT, T_H_NEXT, C_FINDNEXT },
    { T_I_REPL, T_H_REPL, C_REPLACE },
    { 0, 0, 0 },
    { T_I_GOTO, T_H_GOTO, C_GOTO },
    { T_I_FUNC, T_H_FUNC, C_FUNC },
    { T_I_DEF, T_H_DEF, C_DEF },
    { T_I_USES, T_H_USES, C_USES },
    { T_I_BACK, T_H_BACK, C_BACK }
};

static struct mitem m_prog[] = {
    { T_I_BUILD, T_H_BUILD, C_BUILD },
    { T_I_REBUILD, T_H_REBUILD, C_REBUILD },
    { T_I_RUN, T_H_RUN, C_RUN },
    { 0, 0, 0 },
    { T_I_NERR, T_H_NERR, C_NEXTERR },
    { T_I_PERR, T_H_PERR, C_PREVERR }
};

static struct mitem m_help[] = {
    { T_I_KEYS, T_H_KEYS, C_KEYS },
    { 0, 0, 0 },
    { T_I_ABOUT, T_H_ABOUT, C_ABOUT }
};

#define NITEMS(a) ((int)(sizeof(a) / sizeof(a[0])))

static struct menu menus[] = {
    { T_M_FILE,   m_file,   NITEMS(m_file)   },
    { T_M_EDIT,   m_edit,   NITEMS(m_edit)   },
    { T_M_VIEW,   m_view,   NITEMS(m_view)   },
    { T_M_SEARCH, m_search, NITEMS(m_search) },
    { T_M_PROG,   m_prog,   NITEMS(m_prog)   },
    { T_M_HELP,   m_help,   NITEMS(m_help)   }      /* a droite de la barre */
};
#define NMENU NITEMS(menus)

static int all_enabled(int cmd)
{
    return cmd != 0;
}

int (*mnu_enabled)(int cmd) = all_enabled;

/* Lettre d'acces d'un libelle (majuscule), 0 s'il n'y en a pas */
int hotkey(char *s)
{
    for (; *s; s++)
        if (*s == '&' && s[1])
            return toupper((unsigned char)s[1]);
    return 0;
}

/* Longueur affichee du libelle (sans le '&' ni la touche) */
int dlen(char *s)
{
    int n = 0;

    for (; *s && *s != '\t'; s++)
        if (*s != '&') n++;
    return n;
}

/* La touche, qui suit la tabulation */
static char *keyname(char *s)
{
    char *p = strchr(s, '\t');

    return p ? p + 1 : "";
}

/* Barre de menus ; sel : menu en surbrillance (-1 : aucun) ;
   hot : lettres d'acces allumees (barre active) */
void mnu_bar(int sel, int hot)
{
    int i, a, w, col = 1;
    char *t;

    scr_fill(MROW, 0, SCOLS, ' ', A_MENU);
    for (i = 0; i < NMENU; i++) {
        t = T(menus[i].title);
        w = dlen(t) + 2;
        if (i == NMENU - 1) col = SCOLS - 1 - w;
        menus[i].col = col;
        col += w;
        a = (i == sel) ? A_MSEL : A_MENU;
        scr_fill(MROW, menus[i].col, w, ' ', a);
        scr_hot(MROW, menus[i].col + 1, t, a,
                hot ? (i == sel ? A_MSELH : A_MHOT) : 0);
    }
}

/* Alt+lettre (touche etendue) : indice du menu, ou -1 */
int mnu_alt(int code)
{
    int pass, c, i;

    for (pass = 0; pass < 2; pass++)
        if ((c = kbd_alt(code, pass)) != 0)
            for (i = 0; i < NMENU; i++)
                if (hotkey(T(menus[i].title)) == c) return i;
    return -1;
}

/* Geometrie du menu deroulant m */
static void geom(int m, int *x, int *w, int *lw)
{
    struct menu *M = menus + m;
    int i, ml = 0, mk = 0, k;

    for (i = 0; i < M->n; i++)
        if (M->it[i].label) {
            k = dlen(T(M->it[i].label));
            if (k > ml) ml = k;
            k = strlen(keyname(T(M->it[i].label)));
            if (k > mk) mk = k;
        }
    *lw = ml;
    *w = ml + mk + 7;                       /* cadre, marges, ecart */
    *x = M->col;
    if (*x + *w + 2 > SCOLS) *x = SCOLS - *w - 2;
}

static void draw_drop(int m, int sel)
{
    struct menu *M = menus + m;
    struct mitem *it;
    int x, w, lw, i, r, a, ok;
    char *key;

    geom(m, &x, &w, &lw);
    scr_box(MROW + 1, x, M->n + 2, w, A_MENU);
    for (i = 0; i < M->n; i++) {
        it = M->it + i;
        r = MROW + 2 + i;
        if (!it->label) {                   /* trait */
            scr_fill(r, x, w, 0xC4, A_MENU);
            scr_fill(r, x, 1, 0xC3, A_MENU);
            scr_fill(r, x + w - 1, 1, 0xB4, A_MENU);
            continue;
        }
        ok = mnu_enabled(it->cmd);
        if (i == sel) a = ok ? A_MSEL : A_MSDIS;
        else a = ok ? A_MENU : A_MDIS;
        scr_fill(r, x + 1, w - 2, ' ', a);
        scr_hot(r, x + 2, T(it->label), a, ok ? (i == sel ? A_MSELH : A_MHOT) : 0);
        key = keyname(T(it->label));
        scr_puts(r, x + w - 2 - strlen(key), key, a);
    }
    scr_shadow(MROW + 1, x, M->n + 2, w);
}

/* Element suivant (dir = 1) ou precedent (-1), en sautant les traits */
static int step(int m, int i, int dir)
{
    int n = menus[m].n, k;

    for (k = 0; k < n; k++) {
        i = (i + dir + n) % n;
        if (menus[m].it[i].label) return i;
    }
    return 0;
}

int mnu_run(int first)
{
    int m = first < 0 ? 0 : first, drop = first >= 0, sel = 0;
    int k, sh, i, h;
    struct mitem *it;

    for (;;) {
        if (ui_paint) ui_paint();
        mnu_bar(m, 1);
        if (drop) {
            draw_drop(m, sel);
            it = menus[m].it + sel;
            st_hint(T(it->help));
        } else
            st_hint(T(T_SB_MENU));
        scr_cursor(SROWS, 0);                   /* curseur cache */
        scr_flush();

        if (kbd_wait()) return C_NONE;          /* Alt seul : on referme */
        k = kbd_get(&sh);

        if (k == K_ESC || k == K_F10) return C_NONE;
        if ((h = mnu_alt(k)) >= 0) {
            m = h;
            drop = 1;
            sel = 0;
            continue;
        }
        if (k == K_LEFT || k == K_RIGHT) {
            m = (m + (k == K_RIGHT ? 1 : NMENU - 1)) % NMENU;
            sel = 0;
            continue;
        }
        if (!drop) {
            if (k == K_ENTER || k == K_DOWN || k == K_UP) {
                drop = 1;
                sel = 0;
            } else if (k > 32 && k < 256) {
                for (i = 0; i < NMENU; i++)
                    if (hotkey(T(menus[i].title)) == toupper(k)) {
                        m = i;
                        drop = 1;
                        sel = 0;
                    }
            }
            continue;
        }
        if (k == K_DOWN) sel = step(m, sel, 1);
        else if (k == K_UP) sel = step(m, sel, -1);
        else if (k == K_HOME) sel = step(m, menus[m].n - 1, 1);
        else if (k == K_END) sel = step(m, 0, -1);
        else if (k == K_ENTER) {
            it = menus[m].it + sel;
            if (mnu_enabled(it->cmd)) return it->cmd;
        } else if (k > 32 && k < 256) {
            for (i = 0; i < menus[m].n; i++) {
                it = menus[m].it + i;
                if (it->label && hotkey(T(it->label)) == toupper(k)) {
                    if (mnu_enabled(it->cmd)) return it->cmd;
                    sel = i;
                }
            }
        }
    }
}
