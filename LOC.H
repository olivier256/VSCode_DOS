/*
 * LOC.H - Textes de l'interface (locales)
 *
 * Aucun texte affiche n'est ecrit dans le reste du programme : on y met
 * T(T_XXX). L'anglais est dans le programme (LOC_EN.C) ; les autres
 * langues sont des fichiers LOCALE.xx, a cote de CODE.EXE, choisis par
 * la ligne locale=xx de CODE.CFG. Un texte absent apparait en anglais.
 *
 * Ajouter une langue : copier LOCALE.EN sous le nom LOCALE.xx et
 * traduire. Rien a recompiler.
 *
 * Ajouter un texte : un nom dans l'enum, une ligne dans LOC_EN.C (avec
 * le meme nom, sans T_), et une dans chaque fichier LOCALE.xx.
 */

#ifndef LOC_H
#define LOC_H

#define T(id)   (loc[id])

enum {
    T_NONE = 0,

    /* Mots communs */
    T_OK, T_CANCEL, T_YES, T_NO, T_ERROR, T_NONAME,

    /* Menus : titres. '&' precede la lettre d'acces, differente pour chacun */
    T_M_FILE, T_M_EDIT, T_M_VIEW, T_M_SEARCH, T_M_PROG, T_M_HELP,

    /* Menus : libelle, tabulation, touche ; puis l'aide de la barre d'etat */
    T_I_NEW, T_H_NEW, T_I_OPEN, T_H_OPEN, T_I_SAVE, T_H_SAVE, T_I_SAVEAS,
    T_H_SAVEAS, T_I_QUIT, T_H_QUIT, T_I_UNDO, T_H_UNDO, T_I_REDO,
    T_H_REDO, T_I_CUT, T_H_CUT, T_I_COPY, T_H_COPY, T_I_PASTE, T_H_PASTE,
    T_I_CLEAR, T_H_CLEAR, T_I_LUP, T_H_LUP, T_I_LDOWN, T_H_LDOWN, T_I_CUP,
    T_H_CUP, T_I_CDOWN, T_H_CDOWN, T_I_LDEL, T_H_LDEL, T_I_SELALL,
    T_H_SELALL, T_I_ZOUT, T_H_ZOUT, T_I_ZIN, T_H_ZIN,
    T_I_STICKY, T_H_STICKY, T_I_FIND, T_H_FIND, T_I_NEXT, T_H_NEXT, T_I_REPL,
    T_H_REPL, T_I_BUILD, T_H_BUILD, T_I_REBUILD, T_H_REBUILD, T_I_RUN, T_H_RUN, T_I_NERR, T_H_NERR,
    T_I_PERR, T_H_PERR, T_I_TERM, T_H_TERM, T_I_PROBS, T_H_PROBS, T_I_PANEL, T_H_PANEL, T_I_TOGGLE, T_H_TOGGLE,
    T_I_GOTO, T_H_GOTO, T_I_FUNC, T_H_FUNC,
    T_I_DEF, T_H_DEF, T_I_USES, T_H_USES, T_I_BACK, T_H_BACK, T_I_KEYS, T_H_KEYS,
    T_I_ABOUT, T_H_ABOUT,

    /* Barre d'etat */
    T_LINE, T_COL, T_SB_MENU, T_SB_BTNS, T_SB_OK, T_SB_DLG, T_SB_PANEL,
    T_SB_TERM,

    /* Messages de la barre d'etat (55 caracteres au plus) */
    T_NOMEM, T_NOMEMINS, T_NOUNDOMEM, T_NOREDO, T_NOUNDO, T_UNDOFAIL,
    T_REDONE, T_UNDONE, T_NOLOC, T_NOFILE, T_NEWFILE, T_WRAPPED,
    T_NOTFOUND, T_NREPL, T_NREPLS, T_NOSEL, T_NOCOPY, T_BUILDING, T_RUNNING, T_NOERR, T_NOFUNC,
    T_USES, T_FILTER, T_NOUSE, T_NODEF, T_SEARCHING,
    T_NLINES, T_NOCFG, T_STKON, T_STKOFF,

    /* Compilation, execution (panneau Sortie) */
    T_PROBLEMS, T_PERROR, T_PWARN, T_NOPROB, T_NOHELP, T_NOHLP,
    T_OUTPUT, T_TERM, T_BUILDOK, T_BUILDKO, T_NERRS, T_NWARNS, T_NOBUILD, T_NOEXE,
    T_NOPROG, T_NORAM, T_NOLAUNCH, T_RETCODE, T_PRESSKEY,

    /* Boites de dialogue. Les boutons d'une meme boite doivent avoir
   des lettres d'acces differentes */
    T_SAVEXIST, T_RECOVER, T_DELBAK, T_QUITAPP, T_ABOUT1, T_MEMEMS,
    T_MEMCONV, T_MEMUSED, T_KOEMS, T_KOCONV, T_KEYBOARD, T_ABOUT,
    T_EXISTS, T_SAVEAS, T_EVERIFY, T_EWRITE, T_SAVE, T_DONTSAVE,
    T_CHANGES, T_MODIFIED, T_TOOBIG, T_EREAD, T_EAUTO,

    /* Chercher, Remplacer (libelles des champs : 20 caracteres au plus) */
    T_FIND, T_REPL, T_FINDWHAT, T_REPLWITH, T_CASE, T_WORD, T_VERIFY,
    T_REPLALL, T_SKIP, T_REPLTHIS, T_GOTO, T_LINENUM,
    T_FUNC, T_FUNCNAME,

    /* Ouvrir, Enregistrer sous (Nom du fichier : 16 caracteres au plus) */
    T_OPEN, T_FILENAME, T_FILES, T_DIRS, T_EDIR, T_EFILE,

    /* Ligne de commande (avant l'ouverture de l'ecran) */
    T_USAGE, T_LONGNAME, T_LOWMEM,

    /* Liste des raccourcis (F1) : de T_KEYS a T_KEYSEND - 1, dans l'ordre */
    T_KEYS, T_K01, T_K02, T_K03, T_K04, T_K05, T_K06, T_K07, T_K08, T_K09,
    T_K10, T_K10B, T_K10C, T_K11, T_K12, T_K12B, T_K12C, T_K13, T_K14, T_K15, T_K16, T_K17, T_K18, T_K19,
    T_K20, T_K21, T_K22, T_K23, T_K24, T_K25, T_K25B, T_K26, T_K27, T_K28, T_K29,
    T_K30, T_K31, T_K32, T_K33, T_K34, T_K35, T_K36, T_K37, T_K38, T_K39, T_K39B, T_K39C, T_K39D, T_K39F, T_K39E,
    T_K40, T_K41, T_K42, T_K43, T_K44, T_K45, T_K46, T_K47, T_K48, T_K49,
    T_K50, T_K51, T_K52, T_K53,

    T_KEYSEND, T_COUNT = T_KEYSEND
};

struct locent {
    int  id;
    char *key;                      /* nom dans les fichiers LOCALE.xx */
    char *s;
};

extern struct locent loc_en[];
extern char *loc[];

void loc_init(void);                /* textes anglais */
int  loc_load(char *code);          /* LOCALE.code ; 0 : fichier introuvable */

#endif
