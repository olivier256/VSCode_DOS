/*
 * LOC_FR.C - Textes de l'interface en francais (voir LOC.H)
 *
 * '\n' : a la ligne. '\t' : separe le libelle d'un menu de sa touche.
 * Les lettres accentuees sont en octal, page de codes 850 (\202 = e aigu).
 */

#include "loc.h"

#define L(key, s)   { T_##key, #key, s },

struct locent loc_fr[] = {

    /* Mots communs */
    L(OK, "OK")
    L(CANCEL, "Annuler")
    L(YES, "Oui")
    L(NO, "Non")
    L(ERROR, "Erreur")
    L(NONAME, "SANS-NOM")

    /* Menus : titres. '&' precede la lettre d'acces, differente pour chacun */
    L(M_FILE, "&Fichier")
    L(M_EDIT, "&Edition")
    L(M_SEARCH, "&Recherche")
    L(M_PROG, "&Programme")
    L(M_HELP, "&Aide")

    /* Menus : libelle, tabulation, touche ; puis l'aide de la barre d'etat */
    L(I_NEW, "&Nouveau\tCtrl+N")
    L(H_NEW, "Commence un nouveau document")
    L(I_OPEN, "&Ouvrir...\tCtrl+O")
    L(H_OPEN, "Charge un fichier existant")
    L(I_SAVE, "&Enregistrer\tCtrl+S")
    L(H_SAVE, "Enregistre le document sous son nom")
    L(I_SAVEAS, "En&registrer sous...\tMaj+Ctrl+S")
    L(H_SAVEAS, "Enregistre le document sous un autre nom")
    L(I_QUIT, "&Quitter\tCtrl+Q")
    L(H_QUIT, "Quitte CODE")
    L(I_UNDO, "&Annuler\tCtrl+Z")
    L(H_UNDO, "Annule la derni\212re modification")
    L(I_REDO, "&Refaire\tCtrl+Y")
    L(H_REDO, "Refait ce qui a \202t\202 annul\202")
    L(I_CUT, "Co&uper\tCtrl+X")
    L(H_CUT,
      "Supprime le texte s\202lectionn\202 et le copie dans le presse-papiers")
    L(I_COPY, "&Copier\tCtrl+C")
    L(H_COPY, "Copie le texte s\202lectionn\202 dans le presse-papiers")
    L(I_PASTE, "C&oller\tCtrl+V")
    L(H_PASTE, "Ins\212re le contenu du presse-papiers")
    L(I_CLEAR, "&Effacer\tSuppr")
    L(H_CLEAR, "Supprime le texte s\202lectionn\202 sans le copier")
    L(I_LUP, "&D\202placer vers le haut\tAlt+Haut")
    L(H_LUP,
      "D\202place vers le haut la ligne ou les lignes s\202lectionn\202es")
    L(I_LDOWN, "D\202p&lacer vers le bas\tAlt+Bas")
    L(H_LDOWN,
      "D\202place vers le bas la ligne ou les lignes s\202lectionn\202es")
    L(I_CUP, "Du&pliquer vers le haut\tMaj+Alt+Haut")
    L(H_CUP,
      "Duplique la ligne ou les lignes s\202lectionn\202es, curseur sur la copie du haut")
    L(I_CDOWN, "Dupli&quer vers le bas\tMaj+Alt+Bas")
    L(H_CDOWN,
      "Duplique la ligne ou les lignes s\202lectionn\202es, curseur sur la copie du bas")
    L(I_LDEL, "&Supprimer la ligne\tMaj+Ctrl+K")
    L(H_LDEL, "Supprime la ligne ou les lignes s\202lectionn\202es")
    L(I_SELALL, "&Tout s\202lectionner\tCtrl+A")
    L(H_SELALL, "S\202lectionne tout le texte")
    L(I_FIND, "&Chercher...\tCtrl+F")
    L(H_FIND, "Cherche le texte sp\202cifi\202")
    L(I_NEXT, "&Poursuivre la recherche\tCtrl+G")
    L(H_NEXT, "Cherche l'occurrence suivante du m\210me texte")
    L(I_REPL, "&Remplacer...\tCtrl+H")
    L(H_REPL, "Remplace un texte par un autre")
    L(I_BUILD, "&Compiler\tF9")
    L(H_BUILD, "Enregistre, puis compile : MAKE.BAT, MAKEFILE ou TCC")
    L(I_RUN, "&Ex\202cuter\tCtrl+F9")
    L(H_RUN, "Compile si n\202cessaire, puis ex\202cute le programme")
    L(I_NERR, "Erreur &suivante\tF8")
    L(H_NERR, "Va \205 l'erreur suivante")
    L(I_PERR, "Erreur &pr\202c\202dente\tMaj+F8")
    L(H_PERR, "Va \205 l'erreur pr\202c\202dente")
    L(I_PANEL, "Panneau S&ortie\tF6")
    L(H_PANEL, "Passe de l'\202diteur au panneau Sortie, et inversement")
    L(I_TERM, "&Terminal")
    L(H_TERM, "Ouvre l'invite de commandes du DOS ; EXIT ram\212ne \205 CODE")
    L(I_KEYS, "&Clavier\tF1")
    L(H_KEYS, "Affiche la liste des raccourcis clavier")
    L(I_ABOUT, "&A propos de...\tCtrl+P")
    L(H_ABOUT, "Version de CODE et m\202moire utilis\202e")

    /* Barre d'etat */
    L(LINE, "Li ")
    L(COL, ", Col ")
    L(SB_MENU, "ENTREE=Menu  ECHAP=Annuler  FLECHE=El\202ment suivant")
    L(SB_BTNS, "ENTREE=Ex\202cuter  ECHAP=Annuler  TAB=Bouton suiv.")
    L(SB_OK, "ENTREE=OK")
    L(SB_DLG,
      "ENTREE=Ex\202cuter  ECHAP=Annuler  TAB=Champ suiv.  FLECHE=El\202m. suiv.")
    L(SB_PANEL, "ENTREE=Aller \205 l'erreur  ECHAP=Fermer  F6=Editeur")

    /* Messages de la barre d'etat (55 caracteres au plus) */
    L(NOMEM, "Memoire pleine")
    L(NOMEMINS, "Memoire pleine : insertion incomplete")
    L(NOUNDOMEM, "Annulation impossible : memoire insuffisante")
    L(NOREDO, "Rien a refaire")
    L(NOUNDO, "Rien a annuler")
    L(UNDOFAIL, "Annulation impossible")
    L(REDONE, "Modification refaite")
    L(UNDONE, "Modification annulee")
    L(NOLOC, "Fichier de langue introuvable : ")
    L(NOFILE, "Fichier introuvable")
    L(NEWFILE, "Nouveau fichier")
    L(WRAPPED, "Recherche reprise au d\202but")
    L(NOTFOUND, "Texte introuvable")
    L(NREPL, " remplacement")
    L(NREPLS, " remplacements")
    L(NOSEL, "Aucune selection")
    L(NOCOPY, "Memoire insuffisante pour copier")
    L(BUILDING, "Compilation en cours...")
    L(NOERR, "Aucune erreur dans le panneau Sortie")

    /* Compilation, execution (panneau Sortie) */
    L(OUTPUT, "Sortie")
    L(BUILDOK, "Compilation r\202ussie")
    L(BUILDKO, "Echec de la compilation")
    L(NERRS, " erreur(s), ")
    L(NWARNS, " avertissement(s)")
    L(NOBUILD,
      "Rien \205 compiler : ni MAKE.BAT, ni MAKEFILE, ni fichier .C")
    L(NOEXE, "Aucun programme .EXE \205 ex\202cuter dans ce r\202pertoire")
    L(NOPROG, "Programme introuvable dans le PATH : ")
    L(NORAM, "M\202moire insuffisante pour lancer : ")
    L(NOLAUNCH, "Impossible de lancer : ")
    L(RETCODE, "Programme termin\202, code ")
    L(PRESSKEY, " Appuyez sur une touche pour revenir \205 CODE ")

    /* Boites de dialogue. Les boutons d'une meme boite doivent avoir
   des lettres d'acces differentes */
    L(SAVEXIST,
      " existe : la session precedente s'est\n"
      "arretee anormalement.\n"
      "\n"
      "Que souhaitez-vous faire ?")
    L(RECOVER, "Recuperer")
    L(DELBAK, "Supprimer la sauvegarde")
    L(QUITAPP, "Quitter CODE")
    L(ABOUT1,
      "Editeur de sources C pour MS-DOS, tire d'ED 5.0.2\n"
      "Turbo C 2.0, modele medium\n"
      "\n"
      "Texte en memoire ")
    L(MEMEMS, "paginee (EMS)")
    L(MEMCONV, "conventionnelle")
    L(MEMUSED, "\nMemoire utilisee : ")
    L(KOEMS, " Ko (conventionnelle + EMS)")
    L(KOCONV, " Ko (conventionnelle)")
    L(KEYBOARD, "Clavier")
    L(ABOUT, "A propos de CODE")
    L(EXISTS, "\nexiste d\202j\205. Voulez-vous le remplacer ?")
    L(SAVEAS, "Enregistrer sous")
    L(EVERIFY,
      "Le texte n'a PAS ete enregistre :\n"
      "la relecture du fichier a echoue.\n"
      "L'original est intact.\n"
      "\n"
      "Enregistrez-le ailleurs avec Ctrl+Maj+S.")
    L(EWRITE,
      "Le texte n'a PAS ete enregistre :\n"
      "erreur d'ecriture (disque plein ou protege ?).\n"
      "\n"
      "Enregistrez-le ailleurs avec Ctrl+Maj+S.")
    L(SAVE, "Enregistrer")
    L(DONTSAVE, "Ne pas enregistrer")
    L(CHANGES, "Modifications")
    L(MODIFIED,
      "Le texte a ete modifie depuis le dernier\n"
      "enregistrement.\n"
      "\n"
      "Que souhaitez-vous faire ?")
    L(TOOBIG,
      "Le fichier est trop grand pour la memoire :\n"
      "seul son debut a ete charge.\n"
      "\n"
      "Enregistrez-le sous un autre nom (Ctrl+Maj+S)\n"
      "pour ne pas ecraser l'original.")
    L(EREAD,
      "Erreur de lecture : le fichier n'a pas ete\n"
      "lu en entier.\n"
      "\n"
      "Enregistrez le texte sous un autre nom (Ctrl+Maj+S)\n"
      "pour ne pas ecraser l'original.")
    L(EAUTO,
      "La sauvegarde automatique a echoue.\n"
      "Votre texte n'est plus protege en cas de panne.\n"
      "\n"
      "Enregistrez-le ailleurs avec Ctrl+Maj+S.")

    /* Chercher, Remplacer (libelles des champs : 20 caracteres au plus) */
    L(FIND, "Chercher")
    L(REPL, "Remplacer")
    L(FINDWHAT, "Texte \205 chercher :")
    L(REPLWITH, "Remplacer par     :")
    L(CASE, "Diff\202rencier Majuscules/minuscules")
    L(WORD, "Mot entier")
    L(VERIFY, "Chercher et v\202rifier")
    L(REPLALL, "Tout remplacer")
    L(SKIP, "Ignorer")
    L(REPLTHIS, "Remplacer cette occurrence ?")

    /* Ouvrir, Enregistrer sous (Nom du fichier : 16 caracteres au plus) */
    L(OPEN, "Ouvrir")
    L(FILENAME, "Nom du fichier :")
    L(FILES, "Fichiers")
    L(DIRS, "R\202p./Lecteur")
    L(EDIR, "Lecteur ou r\202pertoire inaccessible :\n")
    L(EFILE, "Fichier introuvable :\n")

    /* Ligne de commande (avant l'ouverture de l'ecran) */
    L(USAGE,
      " - editeur de sources C pour MS-DOS\n"
      "Usage : CODE [fichier]\n"
      "    Langue : ligne locale=FR ou locale=EN dans CODE.CFG\n"
      "Limites :\n"
      "    - environ 500 Ko en memoire conventionnelle\n"
      "    - 4 Mo en memoire paginee (HIMEM.SYS /NUMHANDLES=128)\n"
      "    - Prevoir environ trois fois la taille du texte en memoire\n"
      "\n"
      "Dans CODE : Alt ou F10 pour les menus, F1 pour la liste des touches.")
    L(LONGNAME, "CODE : nom de fichier trop long.")
    L(LOWMEM, "CODE : memoire insuffisante.")
    L(BADMODE, "CODE : mode video non gere.")

    /* Liste des raccourcis (F1) : de T_KEYS a T_KEYSEND - 1, dans l'ordre */
    L(KEYS, "FICHIER")
    L(K01, "  Ctrl+N               Nouveau")
    L(K02, "  Ctrl+O               Ouvrir")
    L(K03, "  Ctrl+S               Enregistrer")
    L(K04, "  Maj+Ctrl+S           Enregistrer sous")
    L(K05, "  Ctrl+Q               Quitter")
    L(K06, "")
    L(K07, "PROGRAMME")
    L(K08, "  F9                   Compiler")
    L(K09, "  Ctrl+F9              Ex\202cuter")
    L(K10, "  F8, Maj+F8           Erreur suivante, pr\202c\202dente")
    L(K11, "  F6                   Editeur / panneau Sortie")
    L(K12, "  Echap                Ferme le panneau Sortie")
    L(K13, "")
    L(K14, "EDITION")
    L(K15, "  Ctrl+Z               Annuler")
    L(K16, "  Ctrl+Y, Maj+Ctrl+Z   Refaire")
    L(K17, "  Ctrl+X               Couper")
    L(K18, "  Ctrl+C               Copier")
    L(K19, "  Ctrl+V               Coller")
    L(K20, "  Suppr                Effacer (la s\202lection)")
    L(K21, "  Ctrl+A               Tout s\202lectionner")
    L(K22, "  Alt+Haut/Bas         D\202placer la ligne ou le bloc")
    L(K23, "  Maj+Alt+Haut/Bas     Dupliquer la ligne ou le bloc")
    L(K24, "  Maj+Ctrl+K           Supprimer la ligne ou le bloc")
    L(K25, "  Tab                  Tabulation, ou indenter le bloc")
    L(K25B, "  Maj+Tab              D\202sindenter la ligne ou le bloc")
    L(K26, "  Inser                Insertion / remplacement")
    L(K27, "")
    L(K28, "RECHERCHE")
    L(K29, "  Ctrl+F               Chercher")
    L(K30, "  Ctrl+G, F3           Poursuivre la recherche")
    L(K31, "  Ctrl+H               Remplacer")
    L(K32, "")
    L(K33, "DEPLACEMENTS (Maj en plus : s\202lection)")
    L(K34, "  Fl\212ches              Caract\212re, ligne")
    L(K35, "  Ctrl+Gauche/Droite   Mot pr\202c\202dent / suivant")
    L(K36, "  Ctrl+Haut/Bas        D\202but de ligne pr\202c. / suiv.")
    L(K37, "  D\202but, Fin           D\202but / fin de la ligne")
    L(K38, "  PgPrec, PgSuiv       Page pr\202c\202dente / suivante")
    L(K39, "  Ctrl+D\202but, Ctrl+Fin D\202but / fin du texte")
    L(K40, "  Echap                Annule la s\202lection")
    L(K41, "")
    L(K42, "EFFACEMENT")
    L(K43, "  Retour arri\212re, SupprCaract\212re (ou s\202lection)")
    L(K44, "  Ctrl+Retour arri\212re  Mot pr\202c\202dent")
    L(K45, "  Ctrl+Suppr           Mot suivant")
    L(K46, "")
    L(K47, "MENUS ET AIDE")
    L(K48, "  Alt, F10             Active la barre de menus")
    L(K49, "  Alt+F, E, R, P, A    Ouvre un menu")
    L(K50, "  F1                   Cette liste")
    L(K51, "  Ctrl+P               A propos de CODE")
    { 0, 0, 0 }
};
