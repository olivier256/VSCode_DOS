/*
 * LOC_FR.C - Textes de l'interface : francais (voir LOC.H)
 */

#include "loc.h"

struct locent loc_fr[] = {
    /* Mots communs */
    { T_OK, "OK" },
    { T_CANCEL, "Annuler" },
    { T_YES, "Oui" },
    { T_NO, "Non" },
    { T_ERROR, "Erreur" },
    { T_NONAME, "SANS-NOM" },

    /* Menus : titres. '&' precede la lettre d'acces, differente pour chacun */
    { T_M_FILE, "&Fichier" },
    { T_M_EDIT, "&Edition" },
    { T_M_SEARCH, "&Recherche" },
    { T_M_PROG, "&Programme" },
    { T_M_HELP, "&Aide" },

    /* Menus : libelle, tabulation, touche ; puis l'aide de la barre d'etat */
    { T_I_NEW, "&Nouveau\tCtrl+N" },
    { T_H_NEW, "Commence un nouveau document" },
    { T_I_OPEN, "&Ouvrir...\tCtrl+O" },
    { T_H_OPEN, "Charge un fichier existant" },
    { T_I_SAVE, "&Enregistrer\tCtrl+S" },
    { T_H_SAVE, "Enregistre le document sous son nom" },
    { T_I_SAVEAS, "En&registrer sous...\tMaj+Ctrl+S" },
    { T_H_SAVEAS, "Enregistre le document sous un autre nom" },
    { T_I_QUIT, "&Quitter\tCtrl+Q" },
    { T_H_QUIT, "Quitte VSCODE" },
    { T_I_UNDO, "&Annuler\tCtrl+Z" },
    { T_H_UNDO, "Annule la derni\212re modification" },
    { T_I_REDO, "&Refaire\tCtrl+Y" },
    { T_H_REDO, "Refait ce qui a \202t\202 annul\202" },
    { T_I_CUT, "Co&uper\tCtrl+X" },
    { T_H_CUT,
      "Supprime le texte s\202lectionn\202 et le copie dans le presse-papiers" },
    { T_I_COPY, "&Copier\tCtrl+C" },
    { T_H_COPY, "Copie le texte s\202lectionn\202 dans le presse-papiers" },
    { T_I_PASTE, "C&oller\tCtrl+V" },
    { T_H_PASTE, "Ins\212re le contenu du presse-papiers" },
    { T_I_CLEAR, "&Effacer\tSuppr" },
    { T_H_CLEAR, "Supprime le texte s\202lectionn\202 sans le copier" },
    { T_I_SELALL, "&Tout s\202lectionner\tCtrl+A" },
    { T_H_SELALL, "S\202lectionne tout le texte" },
    { T_I_FIND, "&Chercher...\tCtrl+F" },
    { T_H_FIND, "Cherche le texte sp\202cifi\202" },
    { T_I_NEXT, "&Poursuivre la recherche\tCtrl+G" },
    { T_H_NEXT, "Cherche l'occurrence suivante du m\210me texte" },
    { T_I_REPL, "&Remplacer...\tCtrl+H" },
    { T_H_REPL, "Remplace un texte par un autre" },
    { T_I_BUILD, "&Compiler\tF9" },
    { T_H_BUILD, "Enregistre, puis compile : MAKE.BAT, MAKEFILE ou TCC" },
    { T_I_RUN, "&Ex\202cuter\tCtrl+F9" },
    { T_H_RUN, "Compile si n\202cessaire, puis ex\202cute le programme" },
    { T_I_NERR, "Erreur &suivante\tF8" },
    { T_H_NERR, "Va \205 l'erreur suivante" },
    { T_I_PERR, "Erreur &pr\202c\202dente\tMaj+F8" },
    { T_H_PERR, "Va \205 l'erreur pr\202c\202dente" },
    { T_I_PANEL, "Panneau S&ortie\tF6" },
    { T_H_PANEL, "Passe de l'\202diteur au panneau Sortie, et inversement" },
    { T_I_KEYS, "&Clavier\tF1" },
    { T_H_KEYS, "Affiche la liste des raccourcis clavier" },
    { T_I_ABOUT, "&A propos de...\tCtrl+P" },
    { T_H_ABOUT, "Version de VSCODE et m\202moire utilis\202e" },

    /* Barre d'etat */
    { T_LINE, "Li " },
    { T_COL, ", Col " },
    { T_SB_MENU, "ENTREE=Menu  ECHAP=Annuler  FLECHE=El\202ment suivant" },
    { T_SB_BTNS, "ENTREE=Ex\202cuter  ECHAP=Annuler  TAB=Bouton suiv." },
    { T_SB_OK, "ENTREE=OK" },
    { T_SB_DLG,
      "ENTREE=Ex\202cuter  ECHAP=Annuler  TAB=Champ suiv.  FLECHE=El\202m. suiv." },
    { T_SB_PANEL, "ENTREE=Aller \205 l'erreur  ECHAP=Fermer  F6=Editeur" },

    /* Messages de la barre d'etat (55 caracteres au plus) */
    { T_NOMEM, "Memoire pleine" },
    { T_NOMEMINS, "Memoire pleine : insertion incomplete" },
    { T_NOUNDOMEM, "Annulation impossible : memoire insuffisante" },
    { T_NOREDO, "Rien a refaire" },
    { T_NOUNDO, "Rien a annuler" },
    { T_UNDOFAIL, "Annulation impossible" },
    { T_REDONE, "Modification refaite" },
    { T_UNDONE, "Modification annulee" },
    { T_NOFILE, "Fichier introuvable" },
    { T_NEWFILE, "Nouveau fichier" },
    { T_WRAPPED, "Recherche reprise au d\202but" },
    { T_NOTFOUND, "Texte introuvable" },
    { T_NREPL, " remplacement" },
    { T_NREPLS, " remplacements" },
    { T_NOSEL, "Aucune selection" },
    { T_NOCOPY, "Memoire insuffisante pour copier" },
    { T_BUILDING, "Compilation en cours..." },
    { T_NOERR, "Aucune erreur dans le panneau Sortie" },

    /* Compilation, execution (panneau Sortie) */
    { T_OUTPUT, "Sortie" },
    { T_BUILDOK, "Compilation r\202ussie" },
    { T_BUILDKO, "Echec de la compilation" },
    { T_NERRS, " erreur(s), " },
    { T_NWARNS, " avertissement(s)" },
    { T_NOBUILD,
      "Rien \205 compiler : ni MAKE.BAT, ni MAKEFILE, ni fichier .C" },
    { T_NOEXE, "Aucun programme .EXE \205 ex\202cuter dans ce r\202pertoire" },
    { T_NOPROG, "Programme introuvable dans le PATH : " },
    { T_NORAM, "M\202moire insuffisante pour lancer : " },
    { T_NOLAUNCH, "Impossible de lancer : " },
    { T_RETCODE, "Programme termin\202, code " },
    { T_PRESSKEY, " Appuyez sur une touche pour revenir \205 VSCODE " },

    /* Boites de dialogue. Les boutons d'une meme boite doivent commencer
   par des lettres differentes : elles servent de raccourcis */
    { T_SAVEXIST,
      " existe : la session precedente s'est\n"
      "arretee anormalement.\n"
      "\n"
      "Que souhaitez-vous faire ?" },
    { T_RECOVER, "Recuperer" },
    { T_DELBAK, "Supprimer la sauvegarde" },
    { T_QUITVSC, "Quitter VSCODE" },
    { T_ABOUT1,
      "Editeur de sources C pour MS-DOS, tire d'ED 5.0.2\n"
      "Turbo C 2.0, modele small\n"
      "\n"
      "Texte en memoire " },
    { T_MEMEMS, "paginee (EMS)" },
    { T_MEMCONV, "conventionnelle" },
    { T_MEMUSED, "\nMemoire utilisee : " },
    { T_KOEMS, " Ko (conventionnelle + EMS)" },
    { T_KOCONV, " Ko (conventionnelle)" },
    { T_KEYBOARD, "Clavier" },
    { T_ABOUT, "A propos de VSCODE" },
    { T_EXISTS, "\nexiste d\202j\205. Voulez-vous le remplacer ?" },
    { T_SAVEAS, "Enregistrer sous" },
    { T_EVERIFY,
      "Le texte n'a PAS ete enregistre :\n"
      "la relecture du fichier a echoue.\n"
      "L'original est intact.\n"
      "\n"
      "Enregistrez-le ailleurs avec Ctrl+Maj+S." },
    { T_EWRITE,
      "Le texte n'a PAS ete enregistre :\n"
      "erreur d'ecriture (disque plein ou protege ?).\n"
      "\n"
      "Enregistrez-le ailleurs avec Ctrl+Maj+S." },
    { T_SAVE, "Enregistrer" },
    { T_DONTSAVE, "Ne pas enregistrer" },
    { T_CHANGES, "Modifications" },
    { T_MODIFIED,
      "Le texte a ete modifie depuis le dernier\n"
      "enregistrement.\n"
      "\n"
      "Que souhaitez-vous faire ?" },
    { T_TOOBIG,
      "Le fichier est trop grand pour la memoire :\n"
      "seul son debut a ete charge.\n"
      "\n"
      "Enregistrez-le sous un autre nom (Ctrl+Maj+S)\n"
      "pour ne pas ecraser l'original." },
    { T_EREAD,
      "Erreur de lecture : le fichier n'a pas ete\n"
      "lu en entier.\n"
      "\n"
      "Enregistrez le texte sous un autre nom (Ctrl+Maj+S)\n"
      "pour ne pas ecraser l'original." },
    { T_EAUTO,
      "La sauvegarde automatique a echoue.\n"
      "Votre texte n'est plus protege en cas de panne.\n"
      "\n"
      "Enregistrez-le ailleurs avec Ctrl+Maj+S." },

    /* Chercher, Remplacer (libelles des champs : 20 caracteres au plus) */
    { T_FIND, "Chercher" },
    { T_REPL, "Remplacer" },
    { T_FINDWHAT, "Texte \205 chercher :" },
    { T_REPLWITH, "Remplacer par     :" },
    { T_CASE, "Diff\202rencier Majuscules/minuscules" },
    { T_WORD, "Mot entier" },
    { T_VERIFY, "Chercher et v\202rifier" },
    { T_REPLALL, "Tout remplacer" },
    { T_SKIP, "Ignorer" },
    { T_REPLTHIS, "Remplacer cette occurrence ?" },

    /* Ouvrir, Enregistrer sous (Nom du fichier : 16 caracteres au plus) */
    { T_OPEN, "Ouvrir" },
    { T_FILENAME, "Nom du fichier :" },
    { T_FILES, "Fichiers" },
    { T_DIRS, "R\202p./Lecteur" },
    { T_EDIR, "Lecteur ou r\202pertoire inaccessible :\n" },
    { T_EFILE, "Fichier introuvable :\n" },

    /* Ligne de commande (avant l'ouverture de l'ecran) */
    { T_USAGE,
      " - editeur de sources C pour MS-DOS\n"
      "Usage : VSCODE [/L:FR | /L:EN] [fichier]\n"
      "    /L:xx : langue (ou SET VSCLANG=xx dans AUTOEXEC.BAT)\n"
      "Limites :\n"
      "    - environ 500 Ko en memoire conventionnelle\n"
      "    - 4 Mo en memoire paginee (HIMEM.SYS /NUMHANDLES=128)\n"
      "    - Prevoir environ trois fois la taille du texte en memoire\n"
      "\n"
      "Dans VSCODE : Alt ou F10 pour les menus, F1 pour la liste des touches." },
    { T_LONGNAME, "VSCODE : nom de fichier trop long." },
    { T_LOWMEM, "VSCODE : memoire insuffisante." },
    { T_BADMODE, "VSCODE : mode video non gere." },

    /* Liste des raccourcis (F1) : de T_KEYS a T_KEYSEND - 1, dans l'ordre */
    { T_KEYS, "FICHIER" },
    { T_K01, "  Ctrl+N               Nouveau" },
    { T_K02, "  Ctrl+O               Ouvrir" },
    { T_K03, "  Ctrl+S               Enregistrer" },
    { T_K04, "  Maj+Ctrl+S           Enregistrer sous" },
    { T_K05, "  Ctrl+Q               Quitter" },
    { T_K06, "" },
    { T_K07, "PROGRAMME" },
    { T_K08, "  F9                   Compiler" },
    { T_K09, "  Ctrl+F9              Ex\202cuter" },
    { T_K10, "  F8, Maj+F8           Erreur suivante, pr\202c\202dente" },
    { T_K11, "  F6                   Editeur / panneau Sortie" },
    { T_K12, "  Echap                Ferme le panneau Sortie" },
    { T_K13, "" },
    { T_K14, "EDITION" },
    { T_K15, "  Ctrl+Z               Annuler" },
    { T_K16, "  Ctrl+Y, Maj+Ctrl+Z   Refaire" },
    { T_K17, "  Ctrl+X               Couper" },
    { T_K18, "  Ctrl+C               Copier" },
    { T_K19, "  Ctrl+V               Coller" },
    { T_K20, "  Suppr                Effacer (la s\202lection)" },
    { T_K21, "  Ctrl+A               Tout s\202lectionner" },
    { T_K22, "  Tab                  Tabulation (4 colonnes)" },
    { T_K23, "  Inser                Insertion / remplacement" },
    { T_K24, "" },
    { T_K25, "RECHERCHE" },
    { T_K26, "  Ctrl+F               Chercher" },
    { T_K27, "  Ctrl+G, F3           Poursuivre la recherche" },
    { T_K28, "  Ctrl+H               Remplacer" },
    { T_K29, "" },
    { T_K30, "DEPLACEMENTS (Maj en plus : s\202lection)" },
    { T_K31, "  Fl\212ches              Caract\212re, ligne" },
    { T_K32, "  Ctrl+Gauche/Droite   Mot pr\202c\202dent / suivant" },
    { T_K33, "  Ctrl+Haut/Bas        D\202but de ligne pr\202c. / suiv." },
    { T_K34, "  D\202but, Fin           D\202but / fin de la ligne" },
    { T_K35, "  PgPrec, PgSuiv       Page pr\202c\202dente / suivante" },
    { T_K36, "  Ctrl+D\202but, Ctrl+Fin D\202but / fin du texte" },
    { T_K37, "  Echap                Annule la s\202lection" },
    { T_K38, "" },
    { T_K39, "EFFACEMENT" },
    { T_K40, "  Retour arri\212re, SupprCaract\212re (ou s\202lection)" },
    { T_K41, "  Ctrl+Retour arri\212re  Mot pr\202c\202dent" },
    { T_K42, "  Ctrl+Suppr           Mot suivant" },
    { T_K43, "" },
    { T_K44, "MENUS ET AIDE" },
    { T_K45, "  Alt, F10             Active la barre de menus" },
    { T_K46, "  Alt+F, E, R, P, A    Ouvre un menu" },
    { T_K47, "  F1                   Cette liste" },
    { T_K48, "  Ctrl+P               A propos de VSCODE" },
    { 0, 0 }
};
