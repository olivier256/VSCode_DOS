/*
 * CODE.C - CODE : editeur de sources C pour MS-DOS
 *
 * Tire d'ED 5.0.2 (https://github.com/olivier256/ED), dont il garde le
 * moteur et l'ergonomie. Les lignes ne sont jamais coupees : l'affichage
 * defile de cote.
 *
 * Limites : environ 500ko en m�moire conventionnelle,
 *           4Mo en m�moire pagin�e (HIMEM.SYS /NUMHANDLES=128)
 *           Prevoir environ trois fois la taille du texte en m�moire
 *
 * Compilation (Microsoft C 6.0, modele medium) : voir MAKEFILE
 * Usage : CODE [fichier]
 *
 * Boucle principale : on lit une touche, on l'execute, et on ne
 * redessine que s'il ne reste plus de touche en attente. Les
 * repetitions rapides ne s'accumulent donc jamais en retard.
 */

#include <dos.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "code.h"

static pos_t cur = 0;           /* position du curseur */
static pos_t anchor = NOPOS;    /* autre bout de la selection */
static pos_t top = 0;           /* debut de la rangee en haut d'ecran */
static pos_t curpara = 1, npara = 1, clipnl = 0;
static long goal = -1;          /* colonne visee par Haut/Bas */
static int insmode = 1, dirty = 0, neednorm = 0, quit = 0;
static int asdirty = 0;          /* modifie depuis la derniere sauvegarde auto */
static unsigned long lastsave = 0, lastkey = 0;   /* tops d'horloge */

#define T_AUTO   1092L          /* 60 s : sauvegarde automatique... */
#define T_PAUSE  36L            /* ...apres 2 s sans frappe... */
#define T_FORCE  2184L          /* ...ou au bout de 120 s quoi qu'il arrive */
#define T_WIDTH  9L             /* 0,5 s sans frappe : largeur, commentaire */
#define T_MSG    55L            /* 3 s : duree d'un message d'information */
static int trows = 21;          /* rangees de texte affichees (TROWS au plus) */
static int panel = 0;           /* panneau Sortie ouvert */
static int pfocus = 0;          /* ...et le clavier agit sur lui */
static int otab = TAB_OUT;      /* le dernier de Sortie et Terminal : ils
                                   montrent le meme texte */
static int fresh = 0;           /* le probleme choisi n'a pas ete visite */
static long maxw = 0;           /* largeur de la plus longue ligne */
static int wstale = 0;          /* ...a recalculer */
static int crow = 0, ccol = 0;  /* curseur, dans la zone de texte */
static char fname[81];
static char *msg = 0;           /* message de la ligne du bas, ou 0 */
static int msg_warn = 0;        /* avertissement (rouge) et non information */
static unsigned long msg_t = 0; /* top d'horloge de son affichage */
static int as_failed = 0;       /* sauvegarde auto en echec, boite deja montree */
static char findstr[64];       /* texte cherche */
static char repstr[64];         /* texte de remplacement */
static int f_case = 0, f_word = 0;  /* differencier la casse, mot entier */
static int bar_hot = 0;         /* Alt enfonce : lettres d'acces des menus allumees */
static pos_t rs[4 * MAXROWS + 1];

/* Entier non signe en decimal ; rend la fin de la chaine */
char *utos(unsigned long v, char *d)
{
    char t[11];
    int n = 0;

    do {
        t[n++] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v);
    while (n) *d++ = t[--n];
    *d = 0;
    return d;
}

/*
 * Message dans la ligne du bas (la bordure du cadre, remplacee un
 * instant). Information : noir sur cyan, 3 s ou jusqu'a la touche
 * suivante. Avertissement : blanc sur rouge, jusqu'a la touche suivante.
 * Les erreurs a acquitter passent par err_box().
 */
static void say(char *s, int warn)
{
    msg = s;
    msg_warn = warn;
    msg_t = kbd_ticks();
}

static int on_break(void)
{
    return 1;                   /* ignorer Ctrl+Break */
}

/*
 * Erreur critique (disquette absente, disque protege...) : on repond
 * "Echec" a DOS, qui rend une erreur a open()/write(). Sans cela, DOS
 * proposerait "Abandonner", qui tuerait CODE sans liberer l'EMS.
 */
static int on_crit(void)    /* les 4 parametres passes par harderr() sont ignores */
{
    hardresume(3);
    return 3;
}

/* ---------------------------------------------------------------- etat */

static int has_sel(void)  { return anchor != NOPOS && anchor != cur; }
static pos_t sel_a(void)  { return anchor < cur ? anchor : cur; }
static pos_t sel_b(void)  { return anchor < cur ? cur : anchor; }

static void set_cur(pos_t p)
{
    pos_t L = BLEN();

    if (p > L) p = L;
    if (p == 0) curpara = 1;
    else if (p == L) curpara = npara;
    else if (p > cur) curpara += buf_count(cur, p, '\n');
    else if (p < cur) curpara -= buf_count(p, cur, '\n');
    cur = p;
}

static void move_to(pos_t p, int shift)
{
    if (shift) {
        if (anchor == NOPOS) anchor = cur;
    } else
        anchor = NOPOS;
    set_cur(p);
}

static void u_reset(void);
static int hist_yield(void);

/* Largeur du texte, pour la barre de defilement horizontale. Un tres
   gros fichier n'est pas parcouru : on s'en tient aux lignes affichees */
static void measure(void)
{
    wstale = 0;
    if (BLEN() < 262144L) maxw = lay_width();
}

static void new_doc(void)
{
    cur = top = 0;
    anchor = NOPOS;
    curpara = 1;
    npara = buf_count(0, BLEN(), '\n') + 1;
    dirty = asdirty = 0;
    as_failed = 0;
    lastsave = kbd_ticks();
    goal = -1;
    neednorm = 0;
    maxw = 0;
    measure();
    u_reset();
}

/* Debut de la ligne n (1 : la premiere), ou de la derniere */
static pos_t line_pos(pos_t n)
{
    pos_t p = 0, e;

    while (--n > 0 && (e = row_next(p)) <= BLEN()) p = e;
    return p;
}

/* Retient la position dans le document, avant de passer a un autre */
static void leave_doc(void)
{
    pos_put(fname, curpara, cur - row_start(cur),
            buf_count(0, top, '\n') + 1);
}

/* Curseur en ligne l, colonne c (octets depuis le debut), t en haut de
   l'ecran. Le texte a pu changer depuis. */
static void put_cur(pos_t l, pos_t c, pos_t t)
{
    pos_t p = line_pos(l), e = row_next(p) - 1;     /* fin de la ligne */

    set_cur(c < e - p ? p + c : e);
    top = line_pos(t);                  /* render montre le curseur */
    neednorm = 1;
}

/* Revient ou l'on etait la derniere fois */
static void back_doc(void)
{
    pos_t l, c, t;

    if (pos_get(fname, &l, &c, &t)) put_cur(l, c, t);
}

/* Endroits que l'on a quittes pour une definition, une ligne ou une
   fonction, le dernier a la fin : C_BACK y revient */
#define NJUMP   8
static struct jump {
    char  name[81];
    pos_t line, col, top;
} jumps[NJUMP];
static int njump = 0;

static void where_am_i(struct jump *j)
{
    strcpy(j->name, fname);
    j->line = curpara;
    j->col = cur - row_start(cur);
    j->top = buf_count(0, top, '\n') + 1;
}

static void jump_from(struct jump *j)
{
    int i;

    if (njump == NJUMP) {
        for (i = 1; i < NJUMP; i++) jumps[i - 1] = jumps[i];
        njump--;
    }
    jumps[njump++] = *j;
}

/* ---------------------------------------------------------- edition */

static void del_range(pos_t a, pos_t b)
{
    pos_t k;

    anchor = NOPOS;               /* une ancre perimee pointerait n'importe ou */
    if (b <= a) return;
    set_cur(a);
    k = buf_count(a, b, '\n');
    buf_del(a, b - a);
    npara -= k;
    if (a < top) top = (top >= b) ? top - (b - a) : a;
    dirty = asdirty = wstale = 1;
    neednorm = 1;
}

static void del_sel(void)
{
    if (has_sel()) del_range(sel_a(), sel_b());
    anchor = NOPOS;
}

/* Insere une reserve au curseur ; rend le nombre d'octets inseres.
   nlknown : sauts de ligne de la reserve s'ils sont connus, sinon -1 */
static pos_t ins_store(int s, pos_t nlknown)
{
    pos_t n = st_len(s), done, nl;

    if (n == 0) return 0;
    done = st_insert(s, cur);
    while (done == 0 && hist_yield())
        done = st_insert(s, cur);
    if (done == 0) {
        say(T(T_NOMEM), 1);
        return 0;
    }
    nl = (done == n && nlknown >= 0) ? nlknown : buf_count(cur, cur + done, '\n');
    if (done < n) say(T(T_NOMEMINS), 1);
    if (cur < top) top += done;
    cur += done;
    curpara += nl;
    npara += nl;
    dirty = asdirty = wstale = 1;
    neednorm = 1;
    return done;
}

/* ------------------------------------------------------ annulation */

/*
 * Annulation a plusieurs niveaux, limitee seulement par la memoire.
 *
 * La modification courante (position u_p, texte supprime ST_UDEL, texte
 * insere ST_UINS) reste "ouverte" tant que la frappe peut l'allonger.
 * Les precedentes sont rangees dans le journal ST_JRN (pile) ; celles
 * qu'on a annulees sont dans ST_RED. Chronologiquement :
 *
 *      ST_JRN (de la plus ancienne a la plus recente), courante,
 *      puis ST_RED (de la plus recente a la plus ancienne)
 *
 * Annuler remplace, en u_p, le texte insere par le texte supprime ;
 * Refaire fait l'inverse. Une nouvelle modification vide ST_RED.
 *
 * Les frappes successives forment une seule modification, comme dans
 * Word : une suite de caracteres tapes (Retour arriere compris, pour
 * corriger une faute), une suite de Retour arriere, une suite de Suppr.
 * Tout autre commande (deplacement, collage...) termine le groupe.
 *
 * Quand la memoire manque (pour le texte comme pour l'historique), on
 * oublie d'abord ST_RED, puis les plus anciennes modifications : jamais
 * la courante. Si une modification ne peut pas etre memorisee, tout
 * l'historique est abandonne : il ne correspondrait plus au texte.
 */
#define R_NONE  0
#define R_TYPE  1                       /* frappe */
#define R_BKSP  2                       /* Retour arriere */
#define R_DEL   3                       /* Suppr */

static int u_have = 0;          /* une modification courante existe */
static int u_undone = 0;        /* ...et elle est annulee : Refaire possible */
static int u_lost = 0;          /* la derniere n'a pas pu etre memorisee */
static int u_run = R_NONE;      /* groupe qui peut encore s'allonger */
static int u_keep = 0;          /* la commande en cours l'a allonge */
static pos_t u_p = 0;

/* Oublie la modification courante seulement */
static void u_forget(void)
{
    st_clear(ST_UDEL);
    st_clear(ST_UINS);
    u_have = u_undone = 0;
    u_run = R_NONE;
}

/* Oublie tout l'historique */
static void u_reset(void)
{
    u_forget();
    st_clear(ST_JRN);
    st_clear(ST_RED);
    u_lost = 0;
}

/* Une modification n'a pas pu etre memorisee */
static void u_fail(void)
{
    u_reset();
    u_lost = 1;
}

/* Libere de la memoire : "refaire" d'abord, puis les plus anciennes
   modifications (jamais la courante). Rend 1 si quelque chose a ete libere. */
static int hist_yield(void)
{
    if (jn_len(ST_RED)) {
        st_clear(ST_RED);
        return 1;
    }
    if (jn_len(ST_JRN)) {
        jn_drop_oldest(ST_JRN);
        return 1;
    }
    return 0;
}

/* Ajoute un octet a une reserve de la modification courante */
static int u_putc(int s, int c)
{
    while (!st_putc(s, c))
        if (!hist_yield()) return 0;
    return 1;
}

/* Le groupe en cours peut-il s'allonger en genre "run" ? */
static int u_cont(int run)
{
    return u_have && !u_undone && u_run == run;
}

/* La modification courante rejoint le journal. Rend 0 si elle n'a pas
   pu y etre rangee : l'historique est alors abandonne. */
static int u_commit(void)
{
    if (!u_have) return 1;
    if (u_undone || (st_len(ST_UDEL) == 0 && st_len(ST_UINS) == 0)) {
        u_forget();                     /* annulee (rien a refaire) ou vide */
        return 1;
    }
    while (!jn_push(ST_JRN, u_p))
        if (!jn_drop_oldest(ST_JRN)) {
            u_reset();
            return 0;
        }
    u_forget();
    return 1;
}

/* Nouvelle modification en a : [a, b) va etre supprime */
static void u_begin(pos_t a, pos_t b, int run)
{
    st_clear(ST_RED);                   /* plus de "refaire" */
    u_commit();
    u_lost = 0;
    u_p = a;
    while (!st_set(ST_UDEL, a, b))
        if (!hist_yield()) {
            u_fail();
            return;
        }
    u_have = 1;
    u_run = run;
    u_keep = 1;
}

/* Suppression de [a, b) d'un seul coup (selection, mot, couper) */
static void del_rec(pos_t a, pos_t b)
{
    if (b > a) u_begin(a, b, R_NONE);
    del_range(a, b);
}

static void del_sel_rec(void)
{
    if (has_sel()) del_rec(sel_a(), sel_b());
    anchor = NOPOS;
}

/* Retour arriere d'un caractere (sans selection) */
static void bksp_char(void)
{
    int c = buf_at(cur - 1);
    pos_t li = st_len(ST_UINS);

    if (u_cont(R_TYPE) && li > 0 && cur == u_p + li) {
        st_unputc(ST_UINS);             /* faute corrigee pendant la frappe */
        u_keep = 1;
    } else if ((u_cont(R_TYPE) || u_cont(R_BKSP)) && li == 0 &&
               cur == u_p && st_pushc(ST_UDEL, c)) {
        u_p--;                          /* le groupe recule */
        u_keep = 1;
    } else
        u_begin(cur - 1, cur, R_BKSP);
    del_range(cur - 1, cur);
}

/* Suppr d'un caractere (sans selection) */
static void del_char(void)
{
    if (u_cont(R_DEL) && st_len(ST_UINS) == 0 && cur == u_p) {
        if (u_putc(ST_UDEL, buf_at(cur)))
            u_keep = 1;
        else
            u_fail();
    } else
        u_begin(cur, cur + 1, R_DEL);
    del_range(cur, cur + 1);
}

/* La courante ne convient pas : va chercher dans les journaux la
   modification a annuler (redo = 0) ou a refaire (redo = 1).
   Rend 0 s'il n'y en a pas. */
static int u_fetch(int redo)
{
    pos_t p;

    if (!redo) {
        if (jn_len(ST_JRN) == 0) return 0;
        if (u_have) {                   /* la courante, annulee, passe dans "refaire" */
            while (!jn_push(ST_RED, u_p))
                if (!jn_drop_oldest(ST_JRN)) return 0;
            u_forget();
        }
        while (!jn_pop(ST_JRN, &p))
            if (jn_len(ST_JRN) == 0 || !hist_yield()) return 0;
        u_have = 1;
        u_undone = 0;
    } else {
        if (jn_len(ST_RED) == 0) return 0;
        if (u_have && !u_commit()) return 0;
        while (!jn_pop(ST_RED, &p))
            if (jn_len(ST_RED) == 0 || !hist_yield()) return 0;
        u_have = 1;
        u_undone = 1;
    }
    u_p = p;
    u_run = R_NONE;
    return 1;
}

/* Annuler (redo = 0) ou refaire (redo = 1) */
static void do_undo(int redo)
{
    pos_t rem, want, done;

    if (!u_have || u_undone != redo) {
        if (!u_fetch(redo)) {
            if (u_lost)
                say(T(T_NOUNDOMEM), 1);
            else
                say(T(redo ? T_NOREDO : T_NOUNDO), 0);
            return;
        }
    }
    rem = st_len(redo ? ST_UDEL : ST_UINS);
    want = st_len(redo ? ST_UINS : ST_UDEL);
    if (u_p + rem > BLEN()) {           /* ne devrait jamais arriver */
        u_reset();
        say(T(T_UNDOFAIL), 1);
        return;
    }
    anchor = NOPOS;
    set_cur(u_p);
    del_range(u_p, u_p + rem);
    done = ins_store(redo ? ST_UINS : ST_UDEL, -1);
    if (done < want) {                  /* memoire pleine : a moitie fait */
        u_reset();
        return;
    }
    if (rem == want)                    /* lignes deplacees : rien a montrer */
        set_cur(u_p);
    else if (!redo && want)
        anchor = u_p;                   /* texte retabli selectionne */
    u_undone = !redo;
    u_run = R_NONE;
    say(T(redo ? T_REDONE : T_UNDONE), 0);
}

static void type_char(int c)
{
    if (has_sel()) {
        u_begin(sel_a(), sel_b(), R_TYPE);
        del_sel();
    } else if (u_cont(R_TYPE) && cur == u_p + st_len(ST_UINS))
        u_keep = 1;                     /* la frappe continue */
    else
        u_begin(cur, cur, R_TYPE);
    if (!insmode && c != '\n' && cur < BLEN() && buf_at(cur) != '\n') {
        if (u_have && !u_putc(ST_UDEL, buf_at(cur))) u_fail();
        del_range(cur, cur + 1);
    }
    while (!buf_insch(cur, c))
        if (!hist_yield()) {
            say(T(T_NOMEM), 1);
            return;
        }
    if (u_have && !u_putc(ST_UINS, c)) u_fail();
    if (cur < top) top++;
    cur++;
    if (c == '\n') { npara++; curpara++; }
    dirty = asdirty = wstale = 1;
    neednorm = 1;
}

/* Le nom du document, sans le chemin */
static char *base_name(void)
{
    char *p, *base = fname;

    for (p = fname; *p; p++)
        if (*p == '\\' || *p == '/' || *p == ':') base = p + 1;
    return base;
}

/* Tab : une tabulation, toujours en insertion */
static void type_tab(void)
{
    int im = insmode;

    insmode = 1;
    type_char('\t');
    insmode = im;
}

/* Premier caractere non blanc de la ligne r */
static pos_t row_text(pos_t r)
{
    int c;

    while (r < BLEN() && ((c = buf_at(r)) == ' ' || c == '\t')) r++;
    return r;
}

/*
 * Que faire si on appuie sur Entree en p, dans la ligne r ?
 *   0 : p ne suit pas une accolade ouvrante, ou n'est pas en fin de ligne
 *   1 : apres une accolade deja fermee : indenter seulement
 *   2 : apres une accolade a fermer
 * Celle qui la ferme doit commencer sa ligne, avec la meme indentation :
 * sinon, c'est celle d'un bloc plus grand.
 */
static int after_brace(pos_t r, pos_t p)
{
    pos_t b = p, m, mr;

    if (fname[0] && !syn_isc(fname)) return 0;
    while (b > r && (buf_at(b - 1) == ' ' || buf_at(b - 1) == '\t')) b--;
    if (b == r || buf_at(b - 1) != '{') return 0;
    m = row_text(p);
    if (m < BLEN() && buf_at(m) != '\n') return 0;
    if (!syn_match(r, b - 1, &m)) return 0;
    if (m == NOPOS) return 2;
    mr = row_start(m);
    return row_text(mr) == m &&
           col_of(mr, m) == col_of(r, row_text(r)) ? 1 : 2;
}

/* Copie ici l'indentation de la ligne r, sans depasser p */
static void type_indent(pos_t r, pos_t p)
{
    int c;

    for (; r < p && ((c = buf_at(r)) == ' ' || c == '\t'); r++)
        type_char(c);
}

/* Entree : la nouvelle ligne reprend l'indentation de la precedente.
   Apres une accolade ouvrante, elle est indentee d'un cran de plus, et
   l'accolade fermante est ajoutee dessous si elle manque. */
static void type_enter(void)
{
    pos_t p = has_sel() ? sel_a() : cur, r = row_start(p), c;
    int im = insmode, br = has_sel() ? 0 : after_brace(r, p);

    insmode = 1;
    if (br) u_run = R_NONE;             /* s'annule sans la ligne tapee avant */
    type_char('\n');                    /* rien ne bouge avant p */
    type_indent(r, p);
    if (br) type_char('\t');
    if (br == 2) {
        c = cur;
        type_char('\n');
        type_indent(r, p);
        type_char('}');
        set_cur(c);
    }
    insmode = im;
}

/* Retour arriere : dans une indentation faite d'espaces, recule d'un
   taquet ; sinon, d'un caractere */
static void type_bksp(void)
{
    pos_t r = row_start(cur), p;
    int n = 1;

    for (p = r; p < cur && buf_at(p) == ' '; p++)
        ;
    if (p == cur && cur > r)
        n = (int)((cur - r - 1) % lay_tab) + 1;
    while (n-- > 0)
        bksp_char();
}

/* --------------------------------------------------------- mouvements */

static void line_up(int shift)
{
    pos_t r = row_start(cur);

    if (goal < 0) goal = col_of(r, cur);
    if (r == 0) {
        if (shift) move_to(0, shift);
        return;
    }
    move_to(pos_at_col(row_start(r - 1), goal), shift);
}

static void line_down(int shift)
{
    pos_t r = row_start(cur), e;

    if (goal < 0) goal = col_of(r, cur);
    e = row_next(r);
    if (e > BLEN()) {
        if (shift) move_to(BLEN(), shift);
        return;
    }
    move_to(pos_at_col(e, goal), shift);
}

/* Pas de vide sous la fin du texte : la derniere ligne reste au plus haut
   en bas de la zone de texte (si le texte est plus court, top = 0) */
static void clamp_top(void)
{
    pos_t m = row_start(BLEN());
    int i;

    for (i = 0; i < trows - 1 && m > 0; i++)
        m = row_start(m - 1);
    if (top > m) top = m;
}

static void page_down(int shift)
{
    pos_t r = row_start(cur), e, L = BLEN();
    int i, n = trows - 1 - stk_rows();     /* une ligne en commun */

    if (goal < 0) goal = col_of(r, cur);
    for (i = 0; i < n; i++) {
        e = row_next(r);
        if (e > L) break;
        r = e;
        e = row_next(top);
        if (e <= L) top = e;
    }
    clamp_top();
    move_to(pos_at_col(r, goal), shift);
}

static void page_up(int shift)
{
    pos_t r = row_start(cur);
    int i, n = trows - 1 - stk_rows();     /* une ligne en commun */

    if (goal < 0) goal = col_of(r, cur);
    for (i = 0; i < n && r > 0; i++) {
        r = row_start(r - 1);
        if (top > 0) top = row_start(top - 1);
    }
    move_to(pos_at_col(r, goal), shift);
}

/* Fin de la ligne qui contient p */
static pos_t row_end(pos_t p)
{
    return row_next(p) - 1;
}

static int isword(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_' || c >= 128;
}

/* Debut du mot precedent / du mot suivant (convention DOS et Word) */
static pos_t word_left(pos_t p)
{
    while (p > 0 && !isword(buf_at(p - 1))) p--;
    while (p > 0 && isword(buf_at(p - 1))) p--;
    return p;
}

static pos_t word_right(pos_t p)
{
    pos_t L = BLEN();

    while (p < L && isword(buf_at(p))) p++;
    while (p < L && !isword(buf_at(p))) p++;
    return p;
}

static pos_t para_up(pos_t p)
{
    pos_t q;

    if (p > 0 && buf_at(p - 1) == '\n') p--;
    q = buf_rfind(p, '\n');
    return q == NOPOS ? 0L : q + 1;
}

static pos_t para_down(pos_t p)
{
    pos_t q = buf_find(p, '\n');
    return q == NOPOS ? BLEN() : q + 1;
}

/* ------------------------------------------------------------ ecran */

/* Largeur des numeros de ligne, avec l'espace qui les suit */
static int gutter(void)
{
    pos_t v = npara;
    int n = 1;

    while (v >= 10) { v /= 10; n++; }
    return (n < 3 ? 3 : n) + 1;
}

/*
 * Barre d'etat (derniere rangee) : a gauche, le message en cours, le
 * commentaire de la fonction sous le curseur (DOC.C) ou la version ; a droite, la ligne et la colonne du curseur. Le mode de
 * frappe se voit a la forme du curseur (pave : remplacement).
 * Information : blanc sur cyan, 3 s ou jusqu'a la touche suivante.
 * Avertissement : blanc sur rouge, jusqu'a la touche suivante.
 */
#define SPOS    (SCOLS - 21)            /* separateur avant Li, Col */

static void draw_status(void)
{
    int a = (msg && msg_warn) ? A_WARN : A_STAT;
    char t[64], *p, *s = msg;

    if (!s && pfocus) s = T(T_SB_PANEL);
    if (!s) s = doc_at(cur, fname, 0);
    if (!s) s = "CODE " CODE_VERSION;

    scr_fill(SROW, 0, SPOS, ' ', a);
    scr_puts(SROW, 1, s, a);
    scr_fill(SROW, SPOS, SCOLS - SPOS, ' ', A_STAT2);
    scr_fill(SROW, SPOS, 1, 0xB3, A_STAT2);
    strcpy(t, T(T_LINE));
    p = utos(curpara, t + strlen(t));
    strcpy(p, T(T_COL));
    utos(lay_x + ccol + 1, p + strlen(p));
    scr_puts(SROW, SPOS + 2, t, A_STAT2);
}

/* Cadre du texte : rangees TROW0 - 1 et TROW0 + trows */
static void draw_frame(void)
{
    int r, rb = TROW0 + trows;

    scr_fill(TROW0 - 1, 0, SCOLS, 0xC4, A_FRAME);
    scr_fill(TROW0 - 1, 0, 1, 0xDA, A_FRAME);
    scr_fill(TROW0 - 1, SCOLS - 1, 1, 0xBF, A_FRAME);
    for (r = TROW0; r < rb; r++) {
        scr_fill(r, 0, 1, 0xB3, A_FRAME);
        scr_fill(r, SCOLS - 1, 1, 0xB3, A_FRAME);
    }
    scr_fill(rb, 0, SCOLS, 0xC4, A_FRAME);
    scr_fill(rb, 0, 1, 0xC0, A_FRAME);
    scr_fill(rb, SCOLS - 1, 1, 0xD9, A_FRAME);
}

/*
 * Barre de defilement verticale, comme EDIT, dans la colonne droite
 * du cadre : fleches en haut et en bas, rail grise, curseur noir place
 * selon la position du curseur dans le texte. Non cliquable.
 */
static void draw_scroll(void)
{
    pos_t L = BLEN();
    int nrail = trows - 2, k;

    scr_fill(TROW0, SCOLS - 1, 1, 0x18, A_SBAR);                /* fleche haut */
    scr_fill(TROW0 + trows - 1, SCOLS - 1, 1, 0x19, A_SBAR);    /* fleche bas */
    for (k = 0; k < nrail; k++)
        scr_fill(TROW0 + 1 + k, SCOLS - 1, 1, 0xB0, A_SBAR);    /* rail */
    k = L ? (int)((unsigned long)cur * (nrail - 1) / L) : 0;
    scr_fill(TROW0 + 1 + k, SCOLS - 1, 1, ' ', A_THUMB);        /* curseur */
}

/*
 * Barre de defilement horizontale, dans le bas du cadre : le curseur
 * noir donne la place de la fenetre dans la plus longue ligne.
 */
static void draw_hscroll(void)
{
    int r = TROW0 + trows, nrail = TCOLS - 2, k = 0;
    long range = maxw + 1 - (TCOLS - gutter());

    scr_fill(r, TCOL0, 1, 0x1B, A_SBAR);                    /* fleche gauche */
    scr_fill(r, TCOL0 + 1, nrail, 0xB0, A_SBAR);            /* rail */
    scr_fill(r, TCOL0 + TCOLS - 1, 1, 0x1A, A_SBAR);        /* fleche droite */
    if (range > 0) {
        k = (int)(lay_x * (nrail - 1) / range);
        if (k == 0 && lay_x > 0) k = 1;
        if (k > nrail - 1) k = nrail - 1;
    }
    scr_fill(r, TCOL0 + 1 + k, 1, ' ', A_THUMB);
}

/* Nom du fichier centre dans le haut du cadre, en negatif quand le
   clavier agit sur le texte ; '*' devant : modifie */
static void draw_title(void)
{
    char t[40], *p, *base;
    int n = 0;

    base = base_name();
    if (!*base) base = T(T_NONAME);
    t[n++] = ' ';
    if (dirty) { t[n++] = '*'; t[n++] = ' '; }
    for (p = base; *p && n < 30; p++)
        t[n++] = (*p >= 'a' && *p <= 'z') ? (char)(*p - 32) : *p;
    t[n++] = ' ';
    t[n] = 0;
    scr_fill(TROW0 - 1, 1, SCOLS - 2, 0xC4, A_FRAME);
    scr_puts(TROW0 - 1, (SCOLS - n) / 2, t,
             pfocus || out_term ? A_FRAME : A_TITLE);
}

/* Place la fenetre (top, lay_x) pour montrer le curseur ; calcule sa
   place dans la zone de texte (crow, ccol) */
static void place_top(void)
{
    pos_t rc, r, L = BLEN();
    int i, lim = 4 * trows, w = TCOLS - gutter();
    long c;

    if (top > L) top = L;
    if (neednorm) {
        top = row_start(top);
        neednorm = 0;
    }
    rc = row_start(cur);

    c = col_of(rc, cur);
    if (c < lay_x)                      /* a gauche : montrer le debut de la */
        lay_x = c < w ? 0L : c;          /* ligne (indentation) si possible */
    else if (c >= lay_x + w)
        lay_x = c - w + 1;
    ccol = (int)(c - lay_x);

    if (rc <= top) {
        top = rc;
        crow = 0;
        return;
    }
    r = top;
    i = 0;
    while (i < lim && r < rc) {
        rs[i++] = r;
        r = row_next(r);
    }
    if (r == rc) {
        rs[i] = r;
        if (i >= trows) {
            top = rs[i - trows + 1];
            i = trows - 1;
        }
        crow = i;
        return;
    }
    /* curseur loin : on le place en bas d'ecran */
    top = rc;
    for (i = 0; i < trows - 1 && top > 0; i++)
        top = row_start(top - 1);
    crow = i;
}

/* Pareil, et le rappel de la fonction (STK.C) ne cache pas le curseur */
static void ensure_visible(void)
{
    place_top();
    while (crow < STKH && top > 0 && stk_at(top) != NOPOS) {
        top = row_start(top - 1);
        crow++;
    }
}

/* Numero de ligne n, cale a droite dans les gw - 1 premieres colonnes */
static void draw_num(int row, pos_t n, int gw)
{
    char t[12];
    int k = (int)(utos(n, t) - t);

    scr_fill(row, TCOL0, gw, ' ', A_TEXT);
    scr_puts(row, TCOL0 + gw - 1 - k, t, n == curpara ? A_NUMC : A_NUM);
}

#ifdef CODE_CHECK
/* Banc d'essai : verifie la coherence de l'etat, et l'etat de la
   coloration contre un calcul fait depuis le debut du texte */
static void check(void)
{
    pos_t r = top;
    int i, st = 0;

    for (i = 0; i < crow; i++) r = row_next(r);
    if (crow < STKH && stk_at(top) != NOPOS) {
        printf("RAPPEL sur le curseur, top=%ld crow=%d\n", top, crow);
        exit(3);
    }
    if (r != row_start(cur) || crow >= trows || row_start(top) != top ||
        curpara != buf_count(0, cur, '\n') + 1 ||
        npara != buf_count(0, BLEN(), '\n') + 1) {
        printf("INCOHERENCE cur=%ld top=%ld crow=%d li=%ld/%ld\n",
               cur, top, crow, curpara, npara);
        exit(3);
    }
    for (r = 0; r < top; ) r = syn_line(r, &st, (cell_t *)0, 0L, 0);
    if (r != top || syn_state(top) != st) {
        printf("COLORATION top=%ld r=%ld etat=%d\n", top, r, st);
        exit(3);
    }
}
#endif

/* La fonction ou l'on se trouve, si son debut n'est plus a l'ecran : sa
   ligne et un trait, par-dessus le haut du texte */
static void draw_sticky(int gw)
{
    pos_t p = stk_at(top), r;
    long x = lay_x;
    int st = 0, w = TCOLS - gw;
    cell_t *d = scr_sh + TROW0 * SCOLS + TCOL0 + gw;

    if (p == NOPOS) return;
    r = row_start(p);
    draw_num(TROW0, curpara - crow - buf_count(r, top, '\n'), gw);
    lay_x = lay_sa = lay_sb = 0;        /* toujours depuis la marge */
    lay_row(r, d, w);
    lay_x = x;
    syn_line(r, &st, d, 0L, w);
    scr_fill(TROW0 + 1, TCOL0, TCOLS, 0xC4, A_NUM);
}

/* Compose tout l'ecran dans scr_sh, sans l'afficher (sert aussi de
   fond aux menus : ui_paint) */
static void compose(void)
{
    pos_t r, q, L = BLEN();
    int i, st = 0, gw, w, color = syn_isc(fname);
    cell_t *d;

    stk_c = color;
    ensure_visible();
    gw = gutter();
    w = TCOLS - gw;
    if (has_sel()) {
        lay_sa = sel_a();
        lay_sb = sel_b();
    } else
        lay_sa = lay_sb = 0;

#ifdef CODE_CHECK
    check();
#endif
    if (color) st = syn_state(top);
    r = top;
    for (i = 0; i < trows; i++) {
        if (r > L) {
            scr_fill(TROW0 + i, TCOL0, TCOLS, ' ', A_TEXT);
            continue;
        }
        draw_num(TROW0 + i, curpara - crow + i, gw);
        d = scr_sh + (TROW0 + i) * SCOLS + TCOL0 + gw;
        q = lay_row(r, d, w);
        if (lay_len > maxw) maxw = lay_len;
        if (color) syn_line(r, &st, d, lay_x, w);
        r = q;
    }
    if (color) draw_sticky(gw);
    mnu_bar(-1, bar_hot);
    draw_frame();
    draw_title();
    draw_scroll();
    draw_hscroll();
    if (panel) {
        if (out_tab == TAB_PROB) prob_draw(TROW0 + trows + 1, PROWS, pfocus);
        else out_draw(TROW0 + trows + 1, PROWS, pfocus);
    }
    draw_status();
}

static void render(void)
{
    compose();
    scr_flush();
    if (pfocus) scr_cursor(SROWS, 0);   /* cache */
    else scr_cursor(TROW0 + crow, TCOL0 + gutter() + ccol);
    scr_shape(insmode);
}

/* ------------------------------------------------------- fichiers */

/* Boite d'erreur : un seul bouton, a valider (Entree, Espace ou Echap) */
static void err_box(char *text)
{
    char *ok[1];

    ok[0] = T(T_OK);
    dlg_box(T(T_ERROR), text, ok, 1, 0, 0);
    render();                   /* efface la boite meme si des touches attendent */
}

/*
 * NOM.SAV n'existe que si une session s'est terminee anormalement :
 * CODE le supprime a chaque enregistrement et quand on abandonne les
 * modifications. A l'ouverture de NOM, on demande donc quoi en faire.
 */
#define S_NONE   0              /* pas de NOM.SAV */
#define S_TAKE   1              /* recuperer le texte de NOM.SAV */
#define S_DROP   2              /* supprimer NOM.SAV */
#define S_CANCEL 3              /* quitter (lancement) ou annuler (Ctrl+O) */

static int sav_choice(char *name, int atlaunch)
{
    static char t[160];
    char sav[90], *b[3], *p, *base;
    int r, nb;

    if (!fio_hassav(name)) return S_NONE;
    fio_savname(name, sav);
    base = sav;
    for (p = sav; *p; p++)
        if (*p == '\\' || *p == '/' || *p == ':') base = p + 1;
    strcpy(t, base);
    strcat(t, T(T_SAVEXIST));
    b[0] = T(T_RECOVER);
    if (fio_exists(name)) {
        b[1] = T(T_DELBAK);
        b[2] = T(atlaunch ? T_QUITAPP : T_CANCEL);
        nb = 3;
    } else {                    /* NOM absent : la sauvegarde est la seule copie */
        b[1] = T(atlaunch ? T_QUITAPP : T_CANCEL);
        nb = 2;
    }
    r = dlg_box(T(T_ERROR), t, b, nb, 0, nb - 1);
    render();
    if (r == 0) return S_TAKE;
    return (nb == 3 && r == 1) ? S_DROP : S_CANCEL;
}

/* Ctrl+P : a propos (version, mode et occupation memoire) */
static void about_box(void)
{
    char *ok[1];
    static char t[400];
    unsigned kc, kh;
    char *q;

    buf_mem(&kc, &kh);
    strcpy(t, "CODE version " CODE_VERSION "\n\n");
    strcat(t, T(T_ABOUT1));
    strcat(t, T(buf_where[0] == 'E' ? T_MEMEMS : T_MEMCONV));
    strcat(t, T(T_MEMUSED));
    q = utos(kc, t + strlen(t));
    if (kh) {
        strcpy(q, " + ");
        q = utos(kh, q + 3);
    }
    strcpy(q, T(kh ? T_KOEMS : T_KOCONV));
    ok[0] = T(T_OK);
    dlg_box(T(T_ABOUT), t, ok, 1, 0, 0);
    render();
}

/* Le fichier nm existe deja (et ce n'est pas le document) : le remplacer ? */
static int confirm_overwrite(char *nm)
{
    char *b[2];
    static char t[180];
    int r;

    if (strcmp(nm, fname) == 0 || !fio_exists(nm)) return 1;
    strcpy(t, nm);
    strcat(t, T(T_EXISTS));
    b[0] = T(T_YES);
    b[1] = T(T_NO);
    r = dlg_box(T(T_SAVEAS), t, b, 2, 1, 1);
    render();
    return r == 0;
}

static int do_save(int asname)
{
    char nm[81], old[81];

    strcpy(old, fname);
    if (asname || !fname[0]) {
        if (!fdl_saveas(fname, nm)) {
            render();
            return 0;
        }
        render();
        if (!confirm_overwrite(nm))
            return 0;
        leave_doc();
        strcpy(fname, nm);
    }
    switch (fio_save(fname)) {
    case FIO_OK:
        break;
    case FIO_VERIFY:
        strcpy(fname, old);
        err_box(T(T_EVERIFY));
        return 0;
    default:
        strcpy(fname, old);
        err_box(T(T_EWRITE));
        return 0;
    }
    dirty = asdirty = 0;
    fio_lf = 0;
    lastsave = kbd_ticks();
    fio_unsav(fname);                   /* la sauvegarde auto n'a plus lieu d'etre */
    if (strcmp(old, fname) != 0) fio_unsav(old);
    return 1;
}

static int confirm_discard(void)
{
    char *b[3];
    int r;

    if (!dirty) return 1;
    b[0] = T(T_SAVE);
    b[1] = T(T_DONTSAVE);
    b[2] = T(T_CANCEL);
    r = dlg_box(T(T_CHANGES), T(T_MODIFIED),
                b, 3, 0, 2);
    render();
    if (r == 2) return 0;
    if (r == 0) return do_save(0);
    fio_unsav(fname);                   /* modifications abandonnees */
    return 1;
}

/*
 * Rend 1 si le document courant a ete remplace.
 * how : le choix S_* fait par sav_choice() pour ce fichier.
 *   S_TAKE : on charge NOM.SAV sous le nom NOM, marque modifie ; rien
 *            n'est renomme ni supprime : NOM reste intact jusqu'au
 *            prochain enregistrement, qui supprime NOM.SAV.
 *   S_DROP : on supprime NOM.SAV puis on charge NOM.
 */
static int load_file(char *name, int isnew_ok, int how)
{
    char sav[90];
    int r;

    leave_doc();
    if (how == S_DROP) fio_unsav(name);
    if (how == S_TAKE) {
        fio_savname(name, sav);
        r = fio_load(sav);
    } else
        r = fio_load(name);

    if (r == FIO_NOFILE) {
        if (!isnew_ok) {
            say(T(T_NOFILE), 1);
            return 0;
        }
        buf_reset();
        strcpy(fname, name);
        new_doc();
        say(T(T_NEWFILE), 0);
        return 1;
    }
    strcpy(fname, name);
    new_doc();
    if (how == S_TAKE) dirty = 1;       /* different du fichier sur disque */
    if (r == FIO_NOMEM || r == FIO_ERR) {
        fname[0] = 0;           /* ne pas ecraser l'original par un texte tronque */
        dirty = asdirty = wstale = 1;
        if (r == FIO_NOMEM)
            err_box(T(T_TOOBIG));
        else
            err_box(T(T_EREAD));
    } else
        back_doc();
    return 1;
}

/* Les n octets en p forment-ils un mot entier ? */
static int whole_word(pos_t p, int n)
{
    return (p == 0 || !isword(buf_at(p - 1))) &&
           (p + n >= BLEN() || !isword(buf_at(p + n)));
}

/* Occurrence de findstr a partir de from, selon les options ; NOPOS si aucune */
static pos_t search(pos_t from)
{
    pos_t r;
    int n = strlen(findstr);

    for (;;) {
        r = buf_search(from, findstr, n, f_case);
        if (r == NOPOS || !f_word || whole_word(r, n)) return r;
        from = r + 1;
    }
}

/* Selectionne l'occurrence trouvee en r */
static void select_at(pos_t r, int n)
{
    anchor = NOPOS;
    set_cur(r);
    anchor = r;
    set_cur(r + n);
}

/* Texte propose dans les boites : la selection si elle est courte et
   sur une seule ligne, sinon le mot sous le curseur, sinon le dernier */
static void guess_find(void)
{
    pos_t a, b, p;
    int n = 0;

    if (has_sel()) {
        a = sel_a();
        b = sel_b();
    } else {
        a = cur;
        while (a > 0 && isword(buf_at(a - 1))) a--;
        b = a;
        while (b < BLEN() && isword(buf_at(b))) b++;
    }
    if (b <= a || b - a >= (pos_t)sizeof(findstr)) return;
    for (p = a; p < b; p++)
        if (buf_at(p) == '\n') return;
    for (p = a; p < b; p++)
        findstr[n++] = (char)buf_at(p);
    findstr[n] = 0;
}

static struct dctl fctl[10];

static void fset(int i, int type, int row, int col, int w, char *text)
{
    struct dctl *c = fctl + i;

    memset(c, 0, sizeof(*c));
    c->type = type;
    c->row = row;
    c->col = col;
    c->w = w;
    c->text = text;
}

/*
 * Boite Chercher (rep = 0) ou Remplacer (rep = 1), comme dans EDIT.
 * Rend l'indice du bouton choisi : Chercher : 0 = OK ; Remplacer :
 * 0 = Chercher et verifier, 1 = Tout remplacer ; -1 = Annuler.
 */
static int find_box(int rep)
{
    struct dlg d;
    int r, i = 0, cb;

    guess_find();
    memset(&d, 0, sizeof(d));
    d.title = T(rep ? T_REPL : T_FIND);
    d.c = fctl;
    d.w = rep ? 72 : 66;
    fset(i++, DC_TEXT, 2, 2, 0, T(T_FINDWHAT));
    fset(i, DC_EDIT, 2, 23, d.w - 27, 0);
    fctl[i].buf = findstr;
    fctl[i++].max = sizeof(findstr) - 1;
    if (rep) {
        fset(i++, DC_TEXT, 5, 2, 0, T(T_REPLWITH));
        fset(i, DC_EDIT, 5, 23, d.w - 27, 0);
        fctl[i].buf = repstr;
        fctl[i++].max = sizeof(repstr) - 1;
    }
    cb = rep ? 8 : 5;
    fset(i, DC_CHECK, cb, 4, 0, T(T_CASE));
    fctl[i++].val = f_case;
    fset(i, DC_CHECK, cb, d.w - 20, 0, T(T_WORD));
    fctl[i++].val = f_word;
    d.sep = cb + 2;
    d.h = d.sep + 3;
    if (rep) {
        fset(i++, DC_BTN, 0, 0, 0, T(T_VERIFY));
        fset(i++, DC_BTN, 0, 0, 0, T(T_REPLALL));
    } else
        fset(i++, DC_BTN, 0, 0, 0, T(T_OK));
    fset(i++, DC_BTN, 0, 0, 0, T(T_CANCEL));
    d.nc = i;
    d.def = rep ? i - 3 : i - 2;
    d.cancel = i - 1;
    d.focus = 1;
    r = dlg_run(&d);
    render();
    if (r == d.cancel || !findstr[0]) return -1;
    f_case = fctl[rep ? 4 : 2].val;
    f_word = fctl[rep ? 5 : 3].val;
    return r - d.def;
}

/* Chercher (again = 0 : boite d'abord) */
static void do_find(int again)
{
    pos_t start, r;

    if ((!again || !findstr[0]) && find_box(0) < 0)
        return;
    start = has_sel() ? sel_a() + 1 : cur;
    r = search(start);
    if (r == NOPOS) {
        r = search(0);
        if (r != NOPOS) say(T(T_WRAPPED), 0);
    }
    if (r == NOPOS) {
        say(T(T_NOTFOUND), 0);
        return;
    }
    select_at(r, strlen(findstr));
}

/* Insere n octets au curseur, sans memoriser pour l'annulation */
static int ins_raw(char *t, int n)
{
    int i;

    while (n > 0 && !buf_ins(cur, t, n))
        if (!hist_yield()) {
            say(T(T_NOMEM), 1);
            return 0;
        }
    if (cur < top) top += n;
    cur += n;
    for (i = 0; i < n; i++)
        if (t[i] == '\n') { npara++; curpara++; }
    dirty = asdirty = wstale = 1;
    neednorm = 1;
    return 1;
}

/*
 * Remplace les occurrences comprises entre a et b (b : fin de la
 * derniere) par repstr. Une seule modification pour l'annulation :
 * le texte de [a, b) avant, et le meme passage apres. ask : demander
 * pour chacune (Remplacer / Ignorer / Annuler). Rend le nombre de
 * remplacements ; *stop : Annuler choisi.
 */
static long replace_range(pos_t a, pos_t b, int ask, int *stop)
{
    char *btn[3];
    int n = strlen(findstr), rl = strlen(repstr), ch;
    long count = 0;
    pos_t r = a;

    btn[0] = T(T_REPL);
    btn[1] = T(T_SKIP);
    btn[2] = T(T_CANCEL);
    *stop = 0;
    u_begin(a, b, R_NONE);
    while ((r = search(r)) != NOPOS && r + n <= b) {
        if (ask) {
            select_at(r, n);
            render();
            dlg_avoid = TROW0 + crow;
            ch = dlg_box(T(T_REPL), T(T_REPLTHIS), btn, 3, 0, 2);
            dlg_avoid = -1;
            if (ch == 2) { *stop = 1; break; }
            if (ch == 1) { r += n; continue; }
        }
        del_range(r, r + n);
        if (!ins_raw(repstr, rl)) { *stop = 1; break; }
        b += rl - n;
        r += rl;
        count++;
    }
    anchor = NOPOS;
    if (u_have) {
        if (count == 0)
            u_forget();
        else
            while (!st_set(ST_UINS, a, b))
                if (!hist_yield()) {
                    u_fail();
                    break;
                }
    }
    return count;
}

static void do_replace(void)
{
    static char t[60];
    int how, stop, n;
    pos_t first, last, r, start;
    long count;

    how = find_box(1);
    if (how < 0) return;
    n = strlen(findstr);
    if (how == 1) {                     /* tout remplacer */
        first = search(0);
        if (first == NOPOS) {
            say(T(T_NOTFOUND), 0);
            return;
        }
        for (r = first; r != NOPOS; r = search(r + n))
            last = r;
        count = replace_range(first, last + n, 0, &stop);
    } else {                            /* chercher et verifier, a partir */
        start = has_sel() ? sel_a() : cur;  /* du curseur, puis du debut */
        count = 0;
        if ((r = search(start)) != NOPOS) {
            for (last = r; (r = search(last + n)) != NOPOS; )
                last = r;
            count = replace_range(search(start), last + n, 1, &stop);
        } else
            stop = 0;
        if (!stop && start > 0 && (r = search(0)) != NOPOS && r + n <= start) {
            for (last = r; (r = search(last + n)) != NOPOS && r + n <= start; )
                last = r;
            count += replace_range(search(0), last + n, 1, &stop);
        }
        if (count == 0 && !stop && search(0) == NOPOS) {
            say(T(T_NOTFOUND), 0);
            return;
        }
    }
    utos((unsigned)(count > 65535L ? 65535L : count), t);
    strcat(t, T(count > 1 ? T_NREPLS : T_NREPL));
    say(t, 0);
}

/* ------------------------------------------------- lignes entieres */

/*
 * Lignes touchees par la selection, ou ligne du curseur : [*a, *e), sans
 * le '\n' final. Comme dans VS Code, une ligne ou la selection s'arrete
 * en colonne 1 n'en fait pas partie.
 */
static void sel_lines(pos_t *a, pos_t *e)
{
    pos_t b = has_sel() ? sel_b() : cur;

    *a = row_start(has_sel() ? sel_a() : cur);
    if (b > *a && has_sel() && row_start(b) == b) b--;
    *e = row_end(b);
}

/* Ajoute [a, b) au texte insere de la modification courante */
static int u_add(pos_t a, pos_t b)
{
    for (; a < b; a++)
        if (!u_putc(ST_UINS, buf_at(a))) return 0;
    return 1;
}

/* Remplace [a, b) par le texte insere de la modification courante ;
   place ensuite le curseur en c et l'autre bout de la selection en an */
static void u_apply(pos_t a, pos_t b, pos_t c, pos_t an)
{
    pos_t n = st_len(ST_UINS), done;

    del_range(a, b);
    set_cur(a);
    done = ins_store(ST_UINS, -1);
    if (done < n) {                     /* memoire pleine */
        if (!st_set(ST_UINS, a, a + done)) u_fail();
        return;
    }
    set_cur(c);
    anchor = an > BLEN() ? BLEN() : an; /* NOPOS est negatif */
}

/* Echange le bloc de lignes avec la ligne du dessus (dir = -1) ou du
   dessous (1) ; la selection le suit */
static void move_lines(int dir)
{
    pos_t a, e, o, d, an = anchor;
    int ok;

    sel_lines(&a, &e);
    if (dir < 0) {
        if (a == 0) return;
        o = row_start(a - 1);
        d = o - a;
        u_begin(o, e, R_NONE);
        ok = u_have && u_add(a, e) && u_putc(ST_UINS, '\n') && u_add(o, a - 1);
        a = o;
    } else {
        if (e >= BLEN()) return;
        o = row_end(e + 1);
        d = o - e;
        u_begin(a, o, R_NONE);
        ok = u_have && u_add(e + 1, o) && u_putc(ST_UINS, '\n') && u_add(a, e);
        e = o;
    }
    if (!ok) {                          /* pas de quoi preparer le texte */
        u_fail();
        say(T(T_NOMEM), 1);
        return;
    }
    u_apply(a, e, cur + d, an == NOPOS ? NOPOS : an + d);
}

/* Duplique le bloc de lignes ; le curseur et la selection vont sur la
   copie du haut (dir = -1) ou du bas (1) */
static void copy_lines(int dir)
{
    pos_t a, e, d, an = anchor;

    sel_lines(&a, &e);
    d = dir > 0 ? e - a + 1 : 0;
    u_begin(a, a, R_NONE);
    if (!u_have || !u_add(a, e) || !u_putc(ST_UINS, '\n')) {
        u_fail();
        say(T(T_NOMEM), 1);
        return;
    }
    u_apply(a, a, cur + d, an == NOPOS ? NOPOS : an + d);
}

/* La selection couvre-t-elle plusieurs lignes, ou une ligne entiere ?
   Tab l'indente alors, au lieu de la remplacer */
static int sel_block(void)
{
    pos_t a, b;

    if (!has_sel()) return 0;
    a = sel_a();
    b = sel_b();
    return row_start(a) != row_start(b) || (row_start(a) == a && row_end(a) == b);
}

/* Ce que Maj+Tab enleve au debut de la ligne r : une tabulation, ou les
   espaces qui en tiennent lieu */
static int lead(pos_t r)
{
    int n = 0, c;

    while (n < lay_tab && r + n < BLEN()) {
        c = buf_at(r + n);
        if (c == '\t') return n + 1;
        if (c != ' ') break;
        n++;
    }
    return n;
}

/* Place de p, situe dans la ligne [r, e], quand cette ligne commence en
   r2 et que son debut a recu une tabulation (n = -1) ou perdu n
   caracteres. Un bout de selection en colonne 1 y reste. */
static pos_t shifted(pos_t p, pos_t r, pos_t r2, int n)
{
    p -= r;
    if (p > 0) p = p > n ? p - n : 0;
    return r2 + p;
}

/* Indente (dir = 1) ou desindente (-1) les lignes de la selection, ou
   celle du curseur. Une ligne vide n'est pas indentee. */
static void indent(int dir)
{
    pos_t a, e, r, re, r2, c = cur, an = anchor;
    int n, ok, any = 0;

    sel_lines(&a, &e);
    for (r = a; r <= e && !any; r = re + 1) {
        re = row_end(r);
        any = dir > 0 ? re > r : lead(r) > 0;
    }
    if (!any) return;                   /* rien a faire, rien a annuler */

    u_begin(a, e, R_NONE);
    ok = u_have;
    for (r = r2 = a; r <= e && ok; r = re + 1) {
        re = row_end(r);
        if (dir < 0)
            n = lead(r);
        else {
            n = re > r ? -1 : 0;
            if (n) ok = u_putc(ST_UINS, '\t');
        }
        ok = ok && u_add(n > 0 ? r + n : r, re);
        if (re < e) ok = ok && u_putc(ST_UINS, '\n');
        if (cur >= r && cur <= re) c = shifted(cur, r, r2, n);
        if (anchor >= r && anchor <= re) an = shifted(anchor, r, r2, n);
        r2 += re + 1 - r - n;
    }
    if (!ok) {
        u_fail();
        say(T(T_NOMEM), 1);
        return;
    }
    if (cur > e) c = r2;                /* debut de la ligne d'apres */
    if (anchor > e) an = r2;
    u_apply(a, e, c, an);
}

/* Supprime les lignes ; le curseur garde sa colonne sur la suivante */
static void del_lines(void)
{
    pos_t a, e;
    long c = col_of(row_start(cur), cur);

    sel_lines(&a, &e);
    if (e < BLEN()) e++;                /* avec son '\n'... */
    else if (a > 0) a--;                /* ...ou, a la fin, le precedent */
    del_rec(a, e);
    set_cur(pos_at_col(row_start(cur), c));
}

/* ---------------------------------------------------- aide : clavier */

static void keys_box(void)
{
    struct dlg d;
    struct dctl c[2];

    memset(&d, 0, sizeof(d));
    memset(c, 0, sizeof(c));
    c[0].type = DC_LIST;
    c[0].row = 1;
    c[0].col = 2;
    c[0].w = 58;
    c[0].h = 17;
    c[0].item = loc + T_KEYS;
    c[0].n = T_KEYSEND - T_KEYS;
    c[0].cols = 1;
    c[0].ro = 1;
    c[1].type = DC_BTN;
    c[1].text = T(T_OK);
    d.title = T(T_KEYBOARD);
    d.w = 62;
    d.h = 21;
    d.sep = 18;
    d.c = c;
    d.nc = 2;
    d.def = 1;
    d.cancel = 1;
    d.focus = 0;
    dlg_run(&d);
    render();
}

/* -------------------------------------------------- presse-papiers */

static int do_copy(void)
{
    pos_t a, b;

    if (!has_sel()) {
        say(T(T_NOSEL), 0);
        return 0;
    }
    a = sel_a();
    b = sel_b();
    while (!buf_setclip(a, b))
        if (!hist_yield()) {
            say(T(T_NOCOPY), 1);
            return 0;
        }
    clipnl = buf_count(a, b, '\n');
    return 1;
}

static void do_paste(void)
{
    pos_t done;
    int hadsel = has_sel();

    if (buf_cliplen() == 0) return;
    if (hadsel) {
        u_begin(sel_a(), sel_b(), R_NONE);
        del_sel();
    } else
        u_begin(cur, cur, R_NONE);
    done = ins_store(ST_CLIP, clipnl);
    if (done == 0) {
        if (!hadsel) u_forget();        /* rien n'a change */
    } else if (u_have) {
        while (!st_copy(ST_UINS, ST_CLIP, done))
            if (!hist_yield()) {
                u_fail();
                break;
            }
    }
}

/* ---------------------------------------------- sauvegarde automatique */

/*
 * Pas de processus en arriere-plan sous DOS : on regarde l'horloge du
 * BIOS pendant l'attente du clavier et apres chaque touche. Une minute
 * apres la derniere sauvegarde, on enregistre dans NOM.SAV des que
 * l'utilisateur marque une pause de 2 s, ou au bout de 2 minutes s'il
 * tape sans arret. NOM et NOM.BAK ne sont pas touches.
 */
static int autosave_due(int idle)
{
    unsigned long now = kbd_ticks();

    if (!asdirty) return 0;
    if (now < lastsave || now < lastkey) {  /* minuit : on repart */
        lastsave = lastkey = now;
        return 0;
    }
    if (now - lastsave >= T_FORCE) return 1;
    return idle && now - lastsave >= T_AUTO && now - lastkey >= T_PAUSE;
}

/*
 * Silencieuse tant qu'elle marche. Si elle echoue, une boite le dit
 * une seule fois : on reessaie chaque minute sans redire, jusqu'au
 * prochain succes.
 */
static void autosave(void)
{
    lastsave = kbd_ticks();
    if (fio_autosave(fname) == FIO_OK) {
        asdirty = 0;
        as_failed = 0;
    } else if (!as_failed) {
        as_failed = 1;
        err_box(T(T_EAUTO));
    }
}

/* ------------------------------------ compilation, panneau Sortie */

static void set_panel(int on)
{
    panel = on;
    trows = on ? TROWS - PROWS - 1 : TROWS;
    if (!on) pfocus = 0;
}

/* Zoom : hauteurs d'ecran possibles */
static int heights[] = { 25, 28, 30, 34, 50 };
#define NH ((int)(sizeof(heights) / sizeof(heights[0])))

/* La hauteur n, ou 25 si elle n'existe pas */
static int height_ok(int n)
{
    int i;

    for (i = 0; i < NH; i++)
        if (heights[i] == n) return n;
    return 25;
}

/* Cran suivant (d = 1 : lettres plus petites) ou precedent (-1), retenu dans
   CODE.CFG */
static void do_zoom(int d)
{
    static char m[40];
    int i = 0;

    while (i < NH - 1 && heights[i] != SROWS) i++;
    i += d;
    if (i < 0 || i >= NH || !scr_vga()) return;
    scr_lines(heights[i]);
    set_panel(panel);
    clamp_top();
    utos((unsigned long)SROWS, m);
    i = cfg_set("lines", m);
    strcat(m, T(T_NLINES));
    say(i ? m : T(T_NOCFG), !i);
}

/* Montre ou non la fonction en haut du texte ; retenu dans CODE.CFG */
static void do_sticky(void)
{
    stk_on = !stk_on;
    if (cfg_set("sticky", stk_on ? "ON" : "OFF"))
        say(T(stk_on ? T_STKON : T_STKOFF), 0);
    else
        say(T(T_NOCFG), 1);
}

/* Curseur en p, au milieu de l'ecran */
static void goto_pos(pos_t p)
{
    int i;

    move_to(p, 0);
    top = row_start(p);
    for (i = 0; i < trows / 2 && top > 0; i++)
        top = row_start(top - 1);
    clamp_top();
}

static void goto_line(pos_t n)
{
    goto_pos(line_pos(n));
}

/* Boite Aller a la fonction */
static void do_func(void)
{
    struct jump j;
    pos_t p;
    int r = -1;

    if (!fname[0] || syn_isc(fname)) r = fun_box(curpara, &p);
    render();
    if (r == 1) {
        where_am_i(&j);
        jump_from(&j);
        goto_pos(p);
    } else if (r < 0) say(T(r == -1 ? T_NOFUNC : T_NOMEM), r != -1);
}

/* Boite Aller a la ligne. Au-dela de la fin : la derniere ligne. */
static void do_goto(void)
{
    static char num[9], range[24];
    struct dlg d;
    struct jump j;
    pos_t n = 0;
    char *p;
    int r;

    memset(&d, 0, sizeof(d));
    num[0] = 0;
    strcpy(range, "(1 - ");
    utos((unsigned long)npara, range + strlen(range));
    strcat(range, ")");
    fset(0, DC_TEXT, 2, 2, 0, T(T_LINENUM));
    fset(1, DC_EDIT, 2, 23, 9, 0);
    fctl[1].buf = num;
    fctl[1].max = sizeof(num) - 1;
    fctl[1].cols = 1;
    fset(2, DC_TEXT, 2, 34, 0, range);
    fset(3, DC_BTN, 0, 0, 0, T(T_OK));
    fset(4, DC_BTN, 0, 0, 0, T(T_CANCEL));
    d.title = T(T_GOTO);
    d.c = fctl;
    d.nc = 5;
    d.w = 52;
    d.sep = 4;
    d.h = 7;
    d.focus = 1;
    d.def = 3;
    d.cancel = 4;
    r = dlg_run(&d);
    render();
    for (p = num; *p; p++) n = n * 10 + (*p - '0');
    if (r != d.cancel && num[0]) {
        where_am_i(&j);
        jump_from(&j);
        goto_line(n);
    }
}

/* Ouvre nm, s'il ne l'est pas deja ; rend 0 si on y renonce */
static int open_other(char *nm)
{
    int how;

    if (strcmp(nm, fname) == 0) return 1;
    if (!fio_exists(nm)) {
        say(T(T_NOFILE), 1);
        return 0;
    }
    how = sav_choice(nm, 0);
    return how != S_CANCEL && confirm_discard() && load_file(nm, 0, how);
}

/* ...a la ligne line */
static void goto_file(char *nm, pos_t line)
{
    if (!open_other(nm)) return;
    goto_line(line);
    pfocus = 0;
}

/* Boite des appels de la fonction sous le curseur */
static void do_uses(void)
{
    struct jump j;
    char path[96], nm[81], *q;
    pos_t p;
    int r, k = 0;

    say(T(T_SEARCHING), 0);
    render();
    msg = 0;
    strcpy(path, fname);
    for (q = path; *q; q++)
        if (*q == '\\' || *q == ':') k = (int)(q - path) + 1;
    r = use_box(cur, fname, curpara, path + k, &p);
    render();
    if (r < 0) say(T(r == -1 ? T_NOUSE : T_NOMEM), r != -1);
    if (r != 1) return;
    where_am_i(&j);
    if (strcmp(path, fname) != 0) {
        if (strlen(path) > 80) return;
        fdl_full(path, nm);
        if (!open_other(nm)) return;
    }
    jump_from(&j);
    goto_pos(p < BLEN() ? p : BLEN());
}

/* Va a la definition de la fonction sous le curseur */
static void do_def(void)
{
    struct jump j;
    char path[160], nm[81];
    pos_t p;
    int r;

    say(T(T_SEARCHING), 0);
    render();
    msg = 0;
    r = doc_find(cur, fname, path, &p);
    if (r == 2) return;                 /* on y est */
    if (r == 0 || strlen(path) > 80) {
        say(T(T_NODEF), 0);
        return;
    }
    where_am_i(&j);
    if (strcmp(path, fname) != 0) {
        fdl_full(path, nm);
        if (!open_other(nm)) return;
    }
    jump_from(&j);
    goto_pos(p < BLEN() ? p : BLEN());
}

/* Revient d'ou l'on vient */
static void do_back(void)
{
    struct jump *j;

    while (njump > 0) {
        j = jumps + njump - 1;
        if (j->name[0] || !fname[0]) {
            if (!open_other(j->name)) return;
            put_cur(j->line, j->col, j->top);
            njump--;
            return;
        }
        njump--;                        /* un texte sans nom, abandonne */
    }
}

/* Va a l'endroit du probleme n ; rend 0 s'il n'en a pas */
static int goto_prob(int n)
{
    struct prob p;
    char nm[81];

    if (n < 0 || n >= prob_count()) return 0;
    prob_get(n, &p);
    if (!p.line || !prg_full(prob_dir(), p.file, nm)) return 0;
    prob_select(n);
    fresh = 0;
    goto_file(nm, p.line);
    return 1;
}

/* Va a l'endroit de l'erreur decrite par la ligne n du panneau ; rend 0
   si cette ligne n'en designe pas */
static int goto_error(int n)
{
    char t[OUTW], nm[81];
    pos_t line;

    out_line(n, t);
    if (!prg_parse(t, nm, &line) || !line) return 0;
    out_select(n);
    goto_file(nm, line);
    return 1;
}

/* Probleme suivant (dir = 1) ou precedent (-1), sans boucler */
static void next_error(int dir)
{
    int i = prob_sel;

    if (!fresh || dir < 0) i += dir;
    if (prob_count()) {
        if (!panel) set_panel(1);
        out_tab = TAB_PROB;
    }
    for (; i >= 0 && i < prob_count(); i += dir)
        if (goto_prob(i)) return;
    say(T(T_NOERR), 0);
}

/* Fiche d'aide de la ligne choisie du panneau ; rend 0 si ce n'est pas un
   message d'erreur */
static int panel_help(void)
{
    struct prob p;
    char t[OUTW];
    int r;

    if (out_tab == TAB_PROB) {
        if (!prob_count()) return 0;
        prob_get(prob_sel, &p);
    } else {
        out_line(out_sel, t);
        if (!prg_split(t, &p)) return 0;
    }
    r = p.code[0] ? hlp_box(p.code) : 0;
    render();
    if (r != 1) say(T(r == 0 ? T_NOHELP : r == -1 ? T_NOHLP : T_NOMEM), r != 0);
    return 1;
}

/* Enregistre puis compile ; lazy : seulement si necessaire. Rend 1 si
   le programme est pret. */
static int do_build(int how)
{
    static char t[OUTW];
    int ok;

    /* fio_lf : TCC ne comprend pas les fins de ligne d'Unix ou de macOS ;
       enregistrer les met en CR LF */
    if ((dirty || fio_lf || !fname[0]) && !do_save(0)) return 0;
    if (!out_open()) {
        say(T(T_NOMEM), 1);
        return 0;
    }
    set_panel(1);
    out_tab = otab = TAB_OUT;
    out_clear();
    say(T(T_BUILDING), 0);
    render();
    ok = prg_build(fname, how);
    out_line(out_count() - 1, t);       /* le bilan, dans la barre d'etat */
    say(t, !ok);
    if (prob_kind(2) || (ok && prob_count())) out_tab = TAB_PROB;
    fresh = ok;
    if (!ok && !goto_prob(0)) goto_error(out_sel);
    return ok;
}

static void do_run(void)
{
    if (!do_build(B_LAZY)) return;
    out_tab = TAB_OUT;
    say(T(T_RUNNING), 0);
    render();
    msg = 0;
    prg_run(fname);
}

/* Le document n'est pas enregistre, mais la copie de secours est mise a
   jour : ce que l'on lance de la peut bloquer la machine. */
static void do_term(void)
{
    int r;

    if (asdirty) autosave();
    if (!out_open()) {
        say(T(T_NOMEM), 1);
        return;
    }
    set_panel(1);
    pfocus = 0;
    out_term = 1;
    out_tab = otab = TAB_TERM;
    say(T(T_SB_TERM), 0);
    render();
    r = prg_term(fname);
    out_term = 0;
    msg = 0;
    out_select(out_count() - 1);
    if (r == 0 || r == 2) set_panel(0); /* EXIT et Ctrl+J ferment la fenetre */
    buf_gen++;                          /* les .H ont pu changer (DOC.C) */
}

/* Le clavier agit sur le panneau. Rend 1 si la commande est traitee ;
   sinon, elle concerne l'editeur, qui reprend la main. */
static int panel_cmd(int cmd)
{
    int prob = out_tab == TAB_PROB;
    int n = prob ? prob_sel : out_sel;

    switch (cmd) {
    case C_UP:       n--; break;
    case C_DOWN:     n++; break;
    case C_PGUP:     n -= PROWS - 1; break;
    case C_PGDN:     n += PROWS - 1; break;
    case C_HOME:
    case C_TOP:      n = 0; break;
    case C_END:
    case C_BOTTOM:   n = prob ? prob_count() : out_count(); break;
    case C_ENTER:
        if (prob) goto_prob(n);
        else goto_error(n);
        return 1;
    case C_KEYS:     return panel_help();
    case C_ESC:      pfocus = 0; return 1;
    case C_TERM:     pfocus = 0; return 1;
    case C_TOGGLE:   set_panel(0); return 1;
    default:
        /* frappe et edition : sans effet ici, pour ne pas modifier le
           texte par megarde */
        if (cmd <= C_PASTE || cmd == C_CLEAR || cmd == C_UNDO || cmd == C_REDO ||
            (cmd >= C_LINEUP && cmd <= C_UNTAB))
            return 1;
        if (cmd != C_PANEL && cmd != C_PROBS) pfocus = 0;
        return 0;
    }
    if (prob) prob_select(n);
    else out_select(n);
    return 1;
}

/* -------------------------------------------------------- commandes */

/* Commande disponible ? (les autres sont grisees dans les menus) */
static int cmd_ok(int cmd)
{
    switch (cmd) {
    case C_CUT:
    case C_COPY:
    case C_CLEAR:    return has_sel();
    case C_PASTE:    return buf_cliplen() > 0;
    case C_FINDNEXT: return findstr[0] != 0;
    case C_UNDO:     return (u_have && !u_undone) || jn_len(ST_JRN) > 0;
    case C_REDO:     return (u_have && u_undone) || jn_len(ST_RED) > 0;
    case C_NEXTERR:
    case C_PREVERR:  return prob_count() > 0;
    case C_BACK:     return njump > 0;
    case C_ZOOMOUT:  return scr_vga() && SROWS < MAXROWS;
    case C_ZOOMIN:   return SROWS > 25;
    }
    return cmd != C_NONE;
}

static void do_open(void)
{
    char nm[81];
    int how;

    /* le nom d'abord, puis NOM.SAV, puis le sort du texte en cours :
       Annuler ne doit rien avoir touche */
    if (!fdl_open(nm)) {
        render();
        return;
    }
    render();
    how = sav_choice(nm, 0);
    if (how != S_CANCEL && confirm_discard())
        load_file(nm, 0, how);
}

static void handle(int k, int shift)
{
    int cmd = key_cmd(k), keepgoal = 0, m;
    pos_t p;

    /* Ctrl+K seul est un prefixe dans VS Code : sans effet ici */
    if (cmd == C_DELLINE && !shift) cmd = C_NONE;
    if (cmd == C_ZOOMOUT && shift) cmd = C_ZOOMIN;
    if (cmd == C_OPEN && shift) cmd = C_FUNC;
    u_keep = 0;
    if ((m = mnu_alt(k)) >= 0 || cmd == C_MENU) {
        cmd = mnu_run(m);                   /* menus : la commande choisie */
        shift = 0;
        render();
        if (cmd == C_NONE) {
            u_keep = u_run != R_NONE;       /* le groupe de frappe continue */
            return;
        }
        if (cmd != C_PANEL) pfocus = 0;
    } else if (pfocus && panel_cmd(cmd))
        return;
    switch (cmd) {
    case C_NONE:
        if (k >= 32 && k < 256 && k != 127) type_char(k);
        break;
    case C_LEFT:
        if (!shift && has_sel()) { p = sel_a(); anchor = NOPOS; set_cur(p); }
        else move_to(cur ? cur - 1 : 0, shift);
        break;
    case C_RIGHT:
        if (!shift && has_sel()) { p = sel_b(); anchor = NOPOS; set_cur(p); }
        else move_to(cur + 1, shift);
        break;
    case C_UP:       line_up(shift);   keepgoal = 1; break;
    case C_DOWN:     line_down(shift); keepgoal = 1; break;
    case C_PGUP:     page_up(shift);   keepgoal = 1; break;
    case C_PGDN:     page_down(shift); keepgoal = 1; break;
    case C_HOME:     move_to(row_start(cur), shift); break;
    case C_END:      move_to(row_end(cur), shift); break;
    case C_TOP:      move_to(0, shift); break;
    case C_BOTTOM:   move_to(BLEN(), shift); break;
    case C_WLEFT:    move_to(word_left(cur), shift); break;
    case C_WRIGHT:   move_to(word_right(cur), shift); break;
    case C_PARUP:    move_to(para_up(cur), shift); break;
    case C_PARDOWN:  move_to(para_down(cur), shift); break;
    case C_BKSP:
        if (has_sel()) del_sel_rec();
        else if (cur > 0) type_bksp();
        break;
    case C_DEL:
        if (has_sel()) del_sel_rec();
        else if (cur < BLEN()) del_char();
        break;
    case C_CLEAR:    del_sel_rec(); break;
    case C_WBKSP:
        if (has_sel()) del_sel_rec();
        else del_rec(word_left(cur), cur);
        break;
    case C_WDEL:
        if (has_sel()) del_sel_rec();
        else del_rec(cur, word_right(cur));
        break;
    case C_ENTER:    type_enter(); break;
    case C_TAB:
        if (sel_block()) indent(1);
        else type_tab();
        break;
    case C_UNTAB:    indent(-1); break;
    case C_INS:      insmode = !insmode; break;
    case C_ESC:                             /* la selection, puis le panneau */
        if (has_sel()) anchor = NOPOS;
        else set_panel(0);
        break;
    case C_SELALL:   anchor = 0; set_cur(BLEN()); break;
    case C_COPY:     do_copy(); break;
    case C_CUT:      if (do_copy()) del_sel_rec(); break;
    case C_PASTE:    do_paste(); break;
    case C_FIND:     do_find(0); break;
    case C_FINDNEXT: do_find(1); break;
    case C_REPLACE:  do_replace(); break;
    case C_SAVE:     do_save(shift); break;     /* Maj : enregistrer sous */
    case C_SAVEAS:   do_save(1); break;
    case C_OPEN:     do_open(); break;
    case C_NEW:
        if (confirm_discard()) {
            leave_doc();
            buf_reset();
            fio_lf = 0;
            fname[0] = 0;
            new_doc();
        }
        break;
    case C_QUIT:
        if (confirm_discard()) quit = 1;
        break;
    case C_UNDO:     do_undo(shift); break;     /* Maj : refaire */
    case C_REDO:     do_undo(1); break;
    case C_LINEUP:                              /* Maj : dupliquer */
        if (shift) copy_lines(-1);
        else move_lines(-1);
        break;
    case C_LINEDOWN:
        if (shift) copy_lines(1);
        else move_lines(1);
        break;
    case C_COPYUP:   copy_lines(-1); break;
    case C_COPYDOWN: copy_lines(1); break;
    case C_DELLINE:  del_lines(); break;
    case C_BUILD:    do_build(0); break;
    case C_REBUILD:  do_build(B_ALL); break;
    case C_RUN:      do_run(); break;
    case C_TERM:     do_term(); break;
    case C_ZOOMOUT:  do_zoom(1); break;
    case C_ZOOMIN:   do_zoom(-1); break;
    case C_NEXTERR:  next_error(1); break;
    case C_PREVERR:  next_error(-1); break;
    case C_PANEL:
        if (panel && pfocus && out_tab != TAB_PROB) pfocus = 0;
        else if (out_open()) {
            set_panel(1);
            pfocus = 1;
            out_tab = otab;
        } else
            say(T(T_NOMEM), 1);
        break;
    case C_PROBS:
        if (panel && pfocus && out_tab == TAB_PROB) {
            set_panel(0);
            clamp_top();
        } else if (out_open()) {
            set_panel(1);
            pfocus = 1;
            out_tab = TAB_PROB;
        } else
            say(T(T_NOMEM), 1);
        break;
    case C_TOGGLE:
        if (panel) {
            set_panel(0);
            clamp_top();
        } else if (out_open()) set_panel(1);
        else say(T(T_NOMEM), 1);
        break;
    case C_GOTO:     do_goto(); break;
    case C_FUNC:     do_func(); break;
    case C_DEF:      do_def(); break;
    case C_USES:     do_uses(); break;
    case C_STICKY:   do_sticky(); break;
    case C_BACK:     do_back(); break;
    case C_KEYS:     keys_box(); break;
    case C_ABOUT:    about_box(); break;
    }
    if (!keepgoal) goal = -1;
    if (!u_keep) u_run = R_NONE;        /* le groupe de frappe est clos */
}

static void usage(void)
{
    printf("CODE " CODE_VERSION "%s\n", T(T_USAGE));
}

int main(int argc, char *argv[])
{
    int i, k, shift, oldbrk, how;
    char *file = 0, *a;
    static char full[81], noloc[60];
    char lang[4];

    loc_init();
    cfg_init(argv[0]);
    if (cfg_get("locale", lang, sizeof(lang)) && !loc_load(lang)) {
        strcpy(noloc, T(T_NOLOC));      /* on reste en anglais */
        strcat(noloc, "LOCALE.");
        strcat(noloc, lang);
    }
    for (i = 1; i < argc; i++) {
        a = argv[i];
        if (a[0] == '/' || a[0] == '-') {
            usage();
            return 0;
        } else
            file = a;
    }
    if (file && strlen(file) > 79) {
        puts(T(T_LONGNAME));
        return 1;
    }
    if (!buf_init()) {
        puts(T(T_LOWMEM));
        return 1;
    }
    kbd_init();
    if (cfg_get("lines", lang, sizeof(lang))) scr_h = height_ok(atoi(lang));
    if (cfg_get("sticky", lang, sizeof(lang)))
        stk_on = toupper((unsigned char)lang[1]) != 'F';
    if (cfg_get("tabs", lang, sizeof(lang))) {
        i = atoi(lang);
        if (i >= 2 && i <= 8) lay_tab = i;
    }
    stk_init();
    if (!scr_init()) {
        puts(T(T_LOWMEM));
        buf_done();
        return 1;
    }
    set_panel(0);
    ui_paint = compose;
    mnu_enabled = cmd_ok;
    fdl_init();
    pos_init();

    ctrlbrk(on_break);
    harderr(on_crit);
    oldbrk = getcbrk();
    setcbrk(0);

    fname[0] = 0;
    msg = 0;
    if (file) {                         /* nom complet : le repertoire */
        fdl_full(file, full);           /* affiche par les boites peut changer */
        file = full;
    }
    compose();                          /* fond des boites du demarrage */
    how = sav_choice(file ? file : "", 1);
    if (how == S_CANCEL)
        quit = 1;
    else if (file || how == S_TAKE)
        load_file(file ? file : "", 1, how);
    else {
        if (how == S_DROP) fio_unsav("");
        new_doc();
    }
    if (noloc[0] && !msg) say(noloc, 1);

    while (!quit) {
        k = 0;
        if (!kbd_pending()) {
            render();
            while (!kbd_pending()) {    /* attente du clavier (HLT) */
                if (kbd_alttap()) {     /* Alt seul : la barre de menus */
                    k = K_ALTTAP;
                    break;
                }
                if (kbd_altdown() != bar_hot) { /* Alt enfonce ou relache : */
                    bar_hot = kbd_altdown();    /* les lettres d'acces */
                    render();                   /* s'allument ou s'eteignent */
                }
                if (autosave_due(1)) {
                    autosave();
                    render();
                }
                if (msg && !msg_warn && kbd_ticks() - msg_t >= T_MSG) {
                    msg = 0;            /* l'information a assez dure */
                    render();
                }
                if (wstale && kbd_ticks() - lastkey >= T_WIDTH) {
                    measure();          /* la frappe a pu changer la largeur */
                    render();
                }
                if ((k = stk_due()) != 0 &&
                        (k == 2 || kbd_ticks() - lastkey >= T_WIDTH) &&
                        stk_scan())
                    render();           /* les fonctions ont pu changer */
                k = 0;
                if (!msg && !pfocus && kbd_ticks() - lastkey >= T_WIDTH &&
                        !doc_at(cur, fname, 0) && doc_at(cur, fname, 1))
                    render();           /* curseur pose sur une fonction */
                kbd_idle();
            }
        }
        bar_hot = 0;
        if (k) shift = 0;
        else k = kbd_get(&shift);
        lastkey = kbd_ticks();
        msg = 0;
        handle(k, shift);
        if (autosave_due(0))            /* frappe continue : 2 min maxi */
            autosave();
    }
    leave_doc();
    pos_save();

    scr_done();
    setcbrk(oldbrk);
    buf_done();
    return 0;
}
