/*
 * LOC_EN.C - Textes de l'interface : anglais (voir LOC.H)
 */

#include "loc.h"

struct locent loc_en[] = {
    /* Mots communs */
    { T_OK, "OK" },
    { T_CANCEL, "Cancel" },
    { T_YES, "Yes" },
    { T_NO, "No" },
    { T_ERROR, "Error" },
    { T_NONAME, "UNTITLED" },

    /* Menus : titres. '&' precede la lettre d'acces, differente pour chacun */
    { T_M_FILE, "&File" },
    { T_M_EDIT, "&Edit" },
    { T_M_SEARCH, "&Search" },
    { T_M_PROG, "&Run" },
    { T_M_HELP, "&Help" },

    /* Menus : libelle, tabulation, touche ; puis l'aide de la barre d'etat */
    { T_I_NEW, "&New\tCtrl+N" },
    { T_H_NEW, "Starts a new document" },
    { T_I_OPEN, "&Open...\tCtrl+O" },
    { T_H_OPEN, "Loads an existing file" },
    { T_I_SAVE, "&Save\tCtrl+S" },
    { T_H_SAVE, "Saves the document under its name" },
    { T_I_SAVEAS, "Save &As...\tShift+Ctrl+S" },
    { T_H_SAVEAS, "Saves the document under another name" },
    { T_I_QUIT, "&Quit\tCtrl+Q" },
    { T_H_QUIT, "Quits VSCODE" },
    { T_I_UNDO, "&Undo\tCtrl+Z" },
    { T_H_UNDO, "Undoes the last change" },
    { T_I_REDO, "&Redo\tCtrl+Y" },
    { T_H_REDO, "Redoes what was undone" },
    { T_I_CUT, "Cu&t\tCtrl+X" },
    { T_H_CUT, "Removes the selected text and copies it to the clipboard" },
    { T_I_COPY, "&Copy\tCtrl+C" },
    { T_H_COPY, "Copies the selected text to the clipboard" },
    { T_I_PASTE, "&Paste\tCtrl+V" },
    { T_H_PASTE, "Inserts the clipboard contents" },
    { T_I_CLEAR, "Cl&ear\tDel" },
    { T_H_CLEAR, "Removes the selected text without copying it" },
    { T_I_SELALL, "Select &All\tCtrl+A" },
    { T_H_SELALL, "Selects the whole text" },
    { T_I_FIND, "&Find...\tCtrl+F" },
    { T_H_FIND, "Finds the specified text" },
    { T_I_NEXT, "Find &Next\tCtrl+G" },
    { T_H_NEXT, "Finds the next occurrence of the same text" },
    { T_I_REPL, "&Replace...\tCtrl+H" },
    { T_H_REPL, "Replaces one text with another" },
    { T_I_BUILD, "&Build\tF9" },
    { T_H_BUILD, "Saves, then builds: MAKE.BAT, MAKEFILE or TCC" },
    { T_I_RUN, "&Run\tCtrl+F9" },
    { T_H_RUN, "Builds if needed, then runs the program" },
    { T_I_NERR, "&Next Error\tF8" },
    { T_H_NERR, "Goes to the next error" },
    { T_I_PERR, "&Previous Error\tShift+F8" },
    { T_H_PERR, "Goes to the previous error" },
    { T_I_PANEL, "&Output Panel\tF6" },
    { T_H_PANEL, "Switches between the editor and the Output panel" },
    { T_I_KEYS, "&Keyboard\tF1" },
    { T_H_KEYS, "Shows the list of keyboard shortcuts" },
    { T_I_ABOUT, "&About...\tCtrl+P" },
    { T_H_ABOUT, "VSCODE version and memory used" },

    /* Barre d'etat */
    { T_LINE, "Ln " },
    { T_COL, ", Col " },
    { T_SB_MENU, "ENTER=Menu  ESC=Cancel  ARROW=Next item" },
    { T_SB_BTNS, "ENTER=Execute  ESC=Cancel  TAB=Next button" },
    { T_SB_OK, "ENTER=OK" },
    { T_SB_DLG, "ENTER=Execute  ESC=Cancel  TAB=Next field  ARROW=Next item" },
    { T_SB_PANEL, "ENTER=Go to error  ESC=Close  F6=Editor" },

    /* Messages de la barre d'etat (55 caracteres au plus) */
    { T_NOMEM, "Out of memory" },
    { T_NOMEMINS, "Out of memory: insertion incomplete" },
    { T_NOUNDOMEM, "Cannot undo: not enough memory" },
    { T_NOREDO, "Nothing to redo" },
    { T_NOUNDO, "Nothing to undo" },
    { T_UNDOFAIL, "Cannot undo" },
    { T_REDONE, "Change redone" },
    { T_UNDONE, "Change undone" },
    { T_NOFILE, "File not found" },
    { T_NEWFILE, "New file" },
    { T_WRAPPED, "Search restarted from the top" },
    { T_NOTFOUND, "Text not found" },
    { T_NREPL, " replacement" },
    { T_NREPLS, " replacements" },
    { T_NOSEL, "No selection" },
    { T_NOCOPY, "Not enough memory to copy" },
    { T_BUILDING, "Building..." },
    { T_NOERR, "No error in the Output panel" },

    /* Compilation, execution (panneau Sortie) */
    { T_OUTPUT, "Output" },
    { T_BUILDOK, "Build succeeded" },
    { T_BUILDKO, "Build failed" },
    { T_NERRS, " error(s), " },
    { T_NWARNS, " warning(s)" },
    { T_NOBUILD, "Nothing to build: no MAKE.BAT, no MAKEFILE, no .C file" },
    { T_NOEXE, "No .EXE program to run in this directory" },
    { T_NOPROG, "Program not found in the PATH: " },
    { T_NORAM, "Not enough memory to run: " },
    { T_NOLAUNCH, "Cannot run: " },
    { T_RETCODE, "Program ended, exit code " },
    { T_PRESSKEY, " Press a key to return to VSCODE " },

    /* Boites de dialogue. Les boutons d'une meme boite doivent commencer
   par des lettres differentes : elles servent de raccourcis */
    { T_SAVEXIST,
      " exists: the previous session ended\n"
      "abnormally.\n"
      "\n"
      "What do you want to do?" },
    { T_RECOVER, "Recover" },
    { T_DELBAK, "Delete the backup" },
    { T_QUITVSC, "Quit VSCODE" },
    { T_ABOUT1,
      "C source editor for MS-DOS, derived from ED 5.0.2\n"
      "Turbo C 2.0, small model\n"
      "\n"
      "Text stored in " },
    { T_MEMEMS, "expanded memory (EMS)" },
    { T_MEMCONV, "conventional memory" },
    { T_MEMUSED, "\nMemory used: " },
    { T_KOEMS, " KB (conventional + EMS)" },
    { T_KOCONV, " KB (conventional)" },
    { T_KEYBOARD, "Keyboard" },
    { T_ABOUT, "About VSCODE" },
    { T_EXISTS, "\nalready exists. Do you want to replace it?" },
    { T_SAVEAS, "Save As" },
    { T_EVERIFY,
      "The text was NOT saved:\n"
      "reading the file back failed.\n"
      "The original is intact.\n"
      "\n"
      "Save it elsewhere with Ctrl+Shift+S." },
    { T_EWRITE,
      "The text was NOT saved:\n"
      "write error (disk full or write-protected?).\n"
      "\n"
      "Save it elsewhere with Ctrl+Shift+S." },
    { T_SAVE, "Save" },
    { T_DONTSAVE, "Don't save" },
    { T_CHANGES, "Changes" },
    { T_MODIFIED,
      "The text has changed since it was last\n"
      "saved.\n"
      "\n"
      "What do you want to do?" },
    { T_TOOBIG,
      "The file is too big for the memory:\n"
      "only its beginning was loaded.\n"
      "\n"
      "Save it under another name (Ctrl+Shift+S)\n"
      "so as not to overwrite the original." },
    { T_EREAD,
      "Read error: the file was not read\n"
      "completely.\n"
      "\n"
      "Save the text under another name (Ctrl+Shift+S)\n"
      "so as not to overwrite the original." },
    { T_EAUTO,
      "The automatic backup failed.\n"
      "Your text is no longer protected against a crash.\n"
      "\n"
      "Save it elsewhere with Ctrl+Shift+S." },

    /* Chercher, Remplacer (libelles des champs : 20 caracteres au plus) */
    { T_FIND, "Find" },
    { T_REPL, "Replace" },
    { T_FINDWHAT, "Find what:" },
    { T_REPLWITH, "Replace with:" },
    { T_CASE, "Match case" },
    { T_WORD, "Whole word" },
    { T_VERIFY, "Find and verify" },
    { T_REPLALL, "Replace all" },
    { T_SKIP, "Skip" },
    { T_REPLTHIS, "Replace this occurrence?" },

    /* Ouvrir, Enregistrer sous (Nom du fichier : 16 caracteres au plus) */
    { T_OPEN, "Open" },
    { T_FILENAME, "File name:" },
    { T_FILES, "Files" },
    { T_DIRS, "Dirs/Drives" },
    { T_EDIR, "Drive or directory not accessible:\n" },
    { T_EFILE, "File not found:\n" },

    /* Ligne de commande (avant l'ouverture de l'ecran) */
    { T_USAGE,
      " - C source editor for MS-DOS\n"
      "Usage: VSCODE [/L:FR | /L:EN] [file]\n"
      "    /L:xx: language (or SET VSCLANG=xx in AUTOEXEC.BAT)\n"
      "Limits:\n"
      "    - about 500 KB in conventional memory\n"
      "    - 4 MB in expanded memory (HIMEM.SYS /NUMHANDLES=128)\n"
      "    - Allow about three times the size of the text in memory\n"
      "\n"
      "In VSCODE: Alt or F10 for the menus, F1 for the list of keys." },
    { T_LONGNAME, "VSCODE: file name too long." },
    { T_LOWMEM, "VSCODE: not enough memory." },
    { T_BADMODE, "VSCODE: unsupported video mode." },

    /* Liste des raccourcis (F1) : de T_KEYS a T_KEYSEND - 1, dans l'ordre */
    { T_KEYS, "FILE" },
    { T_K01, "  Ctrl+N               New" },
    { T_K02, "  Ctrl+O               Open" },
    { T_K03, "  Ctrl+S               Save" },
    { T_K04, "  Shift+Ctrl+S         Save as" },
    { T_K05, "  Ctrl+Q               Quit" },
    { T_K06, "" },
    { T_K07, "RUN" },
    { T_K08, "  F9                   Build" },
    { T_K09, "  Ctrl+F9              Run" },
    { T_K10, "  F8, Shift+F8         Next, previous error" },
    { T_K11, "  F6                   Editor / Output panel" },
    { T_K12, "  Esc                  Closes the Output panel" },
    { T_K13, "" },
    { T_K14, "EDIT" },
    { T_K15, "  Ctrl+Z               Undo" },
    { T_K16, "  Ctrl+Y, Shift+Ctrl+Z Redo" },
    { T_K17, "  Ctrl+X               Cut" },
    { T_K18, "  Ctrl+C               Copy" },
    { T_K19, "  Ctrl+V               Paste" },
    { T_K20, "  Del                  Clear (the selection)" },
    { T_K21, "  Ctrl+A               Select all" },
    { T_K22, "  Tab                  Tab (4 columns)" },
    { T_K23, "  Ins                  Insert / overtype" },
    { T_K24, "" },
    { T_K25, "SEARCH" },
    { T_K26, "  Ctrl+F               Find" },
    { T_K27, "  Ctrl+G, F3           Find next" },
    { T_K28, "  Ctrl+H               Replace" },
    { T_K29, "" },
    { T_K30, "MOVEMENTS (with Shift: selection)" },
    { T_K31, "  Arrows               Character, line" },
    { T_K32, "  Ctrl+Left/Right      Previous / next word" },
    { T_K33, "  Ctrl+Up/Down         Start of previous / next line" },
    { T_K34, "  Home, End            Start / end of line" },
    { T_K35, "  PgUp, PgDn           Previous / next page" },
    { T_K36, "  Ctrl+Home, Ctrl+End  Start / end of text" },
    { T_K37, "  Esc                  Cancels the selection" },
    { T_K38, "" },
    { T_K39, "DELETION" },
    { T_K40, "  Backspace, Del       Character (or selection)" },
    { T_K41, "  Ctrl+Backspace       Previous word" },
    { T_K42, "  Ctrl+Del             Next word" },
    { T_K43, "" },
    { T_K44, "MENUS AND HELP" },
    { T_K45, "  Alt, F10             Activates the menu bar" },
    { T_K46, "  Alt+F, E, S, R, H    Opens a menu" },
    { T_K47, "  F1                   This list" },
    { T_K48, "  Ctrl+P               About VSCODE" },
    { 0, 0 }
};
