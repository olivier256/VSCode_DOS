/*
 * LOC_EN.C - Textes de l'interface en anglais (voir LOC.H)
 *
 * '\n' : a la ligne. '\t' : separe le libelle d'un menu de sa touche.
 * Garder les memes textes dans LOCALE.EN, modele des autres langues.
 */

#include "loc.h"

#define L(key, s)   { T_##key, #key, s },

struct locent loc_en[] = {

    /* Mots communs */
    L(OK, "OK")
    L(CANCEL, "Cancel")
    L(YES, "Yes")
    L(NO, "No")
    L(ERROR, "Error")
    L(NONAME, "UNTITLED")

    /* Menus : titres. '&' precede la lettre d'acces, differente pour chacun */
    L(M_FILE, "&File")
    L(M_EDIT, "&Edit")
    L(M_VIEW, "&View")
    L(M_SEARCH, "&Search")
    L(M_PROG, "&Run")
    L(M_HELP, "&Help")

    /* Menus : libelle, tabulation, touche ; puis l'aide de la barre d'etat */
    L(I_NEW, "&New\tCtrl+N")
    L(H_NEW, "Starts a new document")
    L(I_OPEN, "&Open...\tCtrl+O")
    L(H_OPEN, "Loads an existing file")
    L(I_SAVE, "&Save\tCtrl+S")
    L(H_SAVE, "Saves the document under its name")
    L(I_SAVEAS, "Save &As...\tShift+Ctrl+S")
    L(H_SAVEAS, "Saves the document under another name")
    L(I_QUIT, "&Quit\tCtrl+Q")
    L(H_QUIT, "Quits CODE")
    L(I_UNDO, "&Undo\tCtrl+Z")
    L(H_UNDO, "Undoes the last change")
    L(I_REDO, "&Redo\tCtrl+Y")
    L(H_REDO, "Redoes what was undone")
    L(I_CUT, "Cu&t\tCtrl+X")
    L(H_CUT, "Removes the selected text and copies it to the clipboard")
    L(I_COPY, "&Copy\tCtrl+C")
    L(H_COPY, "Copies the selected text to the clipboard")
    L(I_PASTE, "&Paste\tCtrl+V")
    L(H_PASTE, "Inserts the clipboard contents")
    L(I_CLEAR, "Cl&ear\tDel")
    L(H_CLEAR, "Removes the selected text without copying it")
    L(I_LUP, "&Move Line Up\tAlt+Up")
    L(H_LUP, "Moves the line or the selected lines up")
    L(I_LDOWN, "Move Line &Down\tAlt+Down")
    L(H_LDOWN, "Moves the line or the selected lines down")
    L(I_CUP, "Copy &Line Up\tShift+Alt+Up")
    L(H_CUP, "Copies the line or the selected lines, cursor on the upper copy")
    L(I_CDOWN, "Cop&y Line Down\tShift+Alt+Down")
    L(H_CDOWN,
      "Copies the line or the selected lines, cursor on the lower copy")
    L(I_LDEL, "Delete Li&ne\tShift+Ctrl+K")
    L(H_LDEL, "Deletes the line or the selected lines")
    L(I_SELALL, "Select &All\tCtrl+A")
    L(H_SELALL, "Selects the whole text")
    L(I_ZOUT, "Zoom &Out\tCtrl+-")
    L(H_ZOUT, "Smaller characters, more lines on the screen")
    L(I_ZIN, "Zoom &In\tShift+Ctrl+-")
    L(H_ZIN, "Larger characters, fewer lines on the screen")
    L(I_STICKY, "Toggle &Sticky Scroll")
    L(H_STICKY, "Keeps the first line of the function at the top of the text")
    L(I_FIND, "&Find...\tCtrl+F")
    L(H_FIND, "Finds the specified text")
    L(I_NEXT, "Find &Next\tF3")
    L(H_NEXT, "Finds the next occurrence of the same text")
    L(I_REPL, "&Replace...\tCtrl+H")
    L(H_REPL, "Replaces one text with another")
    L(I_BUILD, "&Build\tF9")
    L(H_BUILD, "Saves, then builds: MAKE.BAT, MAKEFILE or .C file")
    L(I_REBUILD, "Rebuild &All")
    L(H_REBUILD, "Same as Build, but also rebuilds what is up to date")
    L(I_RUN, "&Run\tCtrl+F9")
    L(H_RUN, "Builds if needed, then runs the program")
    L(I_NERR, "&Next Error\tF8")
    L(H_NERR, "Goes to the next error")
    L(I_PERR, "&Previous Error\tShift+F8")
    L(H_PERR, "Goes to the previous error")
    L(I_TERM, "&Terminal\tF6")
    L(H_TERM, "Opens the DOS command prompt in the panel")
    L(I_PROBS, "Proble&ms\tShift+Ctrl+M")
    L(H_PROBS, "Lists the errors and warnings; F1 explains the selected one")
    L(I_PANEL, "&Browse Output")
    L(H_PANEL,
      "Moves through the panel with the arrows; ENTER goes to an error")
    L(I_TOGGLE, "Toggle &Panel\tCtrl+J")
    L(H_TOGGLE, "Shows or hides the panel at the bottom of the screen")
    L(I_GOTO, "&Go to Line...\tCtrl+G")
    L(H_GOTO, "Goes to a line, given its number")
    L(I_FUNC, "Go to F&unction...\tShift+Ctrl+O")
    L(H_FUNC, "Lists the functions of the file, to go to one of them")
    L(I_DEF, "Go to &Definition\tF12")
    L(H_DEF, "Goes to where the function under the cursor is defined")
    L(I_USES, "Go to R&eferences...\tShift+F12")
    L(H_USES, "Lists the calls to the function under the cursor")
    L(I_BACK, "Go &Back\tAlt+Left")
    L(H_BACK, "Returns to where you were before the last jump")
    L(I_KEYS, "&Keyboard\tF1")
    L(H_KEYS, "Shows the list of keyboard shortcuts")
    L(I_ABOUT, "&About...\tCtrl+P")
    L(H_ABOUT, "CODE version and memory used")

    /* Barre d'etat */
    L(LINE, "Ln ")
    L(COL, ", Col ")
    L(SB_MENU, "ENTER=Menu  ESC=Cancel  ARROW=Next item")
    L(SB_BTNS, "ENTER=Execute  ESC=Cancel  TAB=Next button")
    L(SB_OK, "ENTER=OK")
    L(SB_DLG, "ENTER=Execute  ESC=Cancel  TAB=Next field  ARROW=Next item")
    L(SB_PANEL, "ENTER=Go to error  F1=Help  ESC=Editor")
    L(SB_TERM, "F6=Editor  CTRL+J=Hide  ALT+ENTER=Full screen")

    /* Messages de la barre d'etat (55 caracteres au plus) */
    L(NOMEM, "Out of memory")
    L(NOMEMINS, "Out of memory: insertion incomplete")
    L(NOUNDOMEM, "Cannot undo: not enough memory")
    L(NOREDO, "Nothing to redo")
    L(NOUNDO, "Nothing to undo")
    L(UNDOFAIL, "Cannot undo")
    L(REDONE, "Change redone")
    L(UNDONE, "Change undone")
    L(NOLOC, "Language file not found: ")
    L(NOFILE, "File not found")
    L(NEWFILE, "New file")
    L(WRAPPED, "Search restarted from the top")
    L(NOTFOUND, "Text not found")
    L(NREPL, " replacement")
    L(NREPLS, " replacements")
    L(NOSEL, "No selection")
    L(NOCOPY, "Not enough memory to copy")
    L(RUNNING, "Running...")
    L(BUILDING, "Building...")
    L(NOERR, "No other problem")
    L(NOFUNC, "No function in this file")
    L(USES, "Calls to ")
    L(FILTER, "Filter:")
    L(NOUSE, "No call found")
    L(NODEF, "Definition not found")
    L(SEARCHING, "Searching...")
    L(NLINES, " lines")
    L(NOCFG, "This setting could not be saved in CODE.CFG")
    L(STKON, "Sticky Scroll is on")
    L(STKOFF, "Sticky Scroll is off")

    /* Compilation, execution (panneau Sortie) */
    L(PROBLEMS, "Problems")
    L(PERROR, "Error")
    L(PWARN, "Warning")
    L(NOPROB, "No problems")
    L(NOHELP, "No help for this message")
    L(NOHLP, "Help files not found (HELPFILES variable)")
    L(OUTPUT, "Output")
    L(TERM, "Terminal")
    L(BUILDOK, "Build succeeded")
    L(BUILDKO, "Build failed")
    L(NERRS, " error(s), ")
    L(NWARNS, " warning(s)")
    L(NOBUILD, "Nothing to build: no MAKE.BAT, no MAKEFILE, no .C file")
    L(NOEXE, "No .EXE program to run in this directory")
    L(NOPROG, "Program not found in the PATH: ")
    L(NORAM, "Not enough memory to run: ")
    L(NOLAUNCH, "Cannot run: ")
    L(RETCODE, "Program ended, exit code ")
    L(PRESSKEY, " Press a key to return to CODE ")

    /* Boites de dialogue. Les boutons d'une meme boite doivent avoir
   des lettres d'acces differentes */
    L(SAVEXIST,
      " exists: the previous session ended\n"
      "abnormally.\n\n"
      "What do you want to do?")
    L(RECOVER, "Recover")
    L(DELBAK, "Delete the backup")
    L(QUITAPP, "Quit CODE")
    L(ABOUT1,
      "C source editor for MS-DOS, derived from ED 5.0.2\n"
      "Microsoft C 6.0, medium model\n\n"
      "Text stored in ")
    L(MEMEMS, "expanded memory (EMS)")
    L(MEMCONV, "conventional memory")
    L(MEMUSED, "\nMemory used: ")
    L(KOEMS, " KB (conventional + EMS)")
    L(KOCONV, " KB (conventional)")
    L(KEYBOARD, "Keyboard")
    L(ABOUT, "About CODE")
    L(EXISTS, "\nalready exists. Do you want to replace it?")
    L(SAVEAS, "Save As")
    L(EVERIFY,
      "The text was NOT saved:\n"
      "reading the file back failed.\n"
      "The original is intact.\n\n"
      "Save it elsewhere with Ctrl+Shift+S.")
    L(EWRITE,
      "The text was NOT saved:\n"
      "write error (disk full or write-protected?).\n\n"
      "Save it elsewhere with Ctrl+Shift+S.")
    L(SAVE, "Save")
    L(DONTSAVE, "Don't save")
    L(CHANGES, "Changes")
    L(MODIFIED,
      "The text has changed since it was last\n"
      "saved.\n\n"
      "What do you want to do?")
    L(TOOBIG,
      "The file is too big for the memory:\n"
      "only its beginning was loaded.\n\n"
      "Save it under another name (Ctrl+Shift+S)\n"
      "so as not to overwrite the original.")
    L(EREAD,
      "Read error: the file was not read\n"
      "completely.\n\n"
      "Save the text under another name (Ctrl+Shift+S)\n"
      "so as not to overwrite the original.")
    L(EAUTO,
      "The automatic backup failed.\n"
      "Your text is no longer protected against a crash.\n\n"
      "Save it elsewhere with Ctrl+Shift+S.")

    /* Chercher, Remplacer (libelles des champs : 20 caracteres au plus) */
    L(FIND, "Find")
    L(REPL, "Replace")
    L(FINDWHAT, "Find what:")
    L(REPLWITH, "Replace with:")
    L(CASE, "Match upper/lowercase")
    L(WORD, "Whole word")
    L(VERIFY, "Find and verify")
    L(REPLALL, "Replace all")
    L(SKIP, "Skip")
    L(REPLTHIS, "Replace this occurrence?")
    L(GOTO, "Go to Line")
    L(LINENUM, "Line number:")
    L(FUNC, "Go to Function")
    L(FUNCNAME, "Function:")

    /* Ouvrir, Enregistrer sous (Nom du fichier : 16 caracteres au plus) */
    L(OPEN, "Open")
    L(FILENAME, "File name:")
    L(FILES, "Files")
    L(DIRS, "Dirs/Drives")
    L(EDIR, "Drive or directory not accessible:\n")
    L(EFILE, "File not found:\n")

    /* Ligne de commande (avant l'ouverture de l'ecran) */
    L(USAGE,
      " - C source editor for MS-DOS\n"
      "Usage: CODE [file]\n"
      "    Language: line locale=FR or locale=EN in CODE.CFG\n"
      "Limits:\n"
      "    - about 500 KB in conventional memory\n"
      "    - 4 MB in expanded memory (HIMEM.SYS /NUMHANDLES=128)\n"
      "    - Allow about three times the size of the text in memory\n\n"
      "In CODE: Alt or F10 for the menus, F1 for the list of keys.")
    L(LONGNAME, "CODE: file name too long.")
    L(LOWMEM, "CODE: not enough memory.")

    /* Liste des raccourcis (F1) : de T_KEYS a T_KEYSEND - 1, dans l'ordre */
    L(KEYS, "FILE")
    L(K01, "  Ctrl+N               New")
    L(K02, "  Ctrl+O               Open")
    L(K03, "  Ctrl+S               Save")
    L(K04, "  Shift+Ctrl+S         Save as")
    L(K05, "  Ctrl+Q               Quit")
    L(K06, "")
    L(K07, "RUN")
    L(K08, "  F9                   Build")
    L(K09, "  Ctrl+F9              Run")
    L(K10, "  F8, Shift+F8         Next, previous error")
    L(K10B, "  Shift+Ctrl+M         Problems")
    L(K10C, "  F1 in the panel      Explains the error")
    L(K11, "  F6                   Terminal / editor")
    L(K12, "  Ctrl+J               Shows / hides the panel")
    L(K12B, "  Alt+Enter            Terminal: window / full screen")
    L(K12C, "  Shift+PgUp, PgDn     Terminal: scroll up / down")
    L(K13, "")
    L(K14, "EDIT")
    L(K15, "  Ctrl+Z               Undo")
    L(K16, "  Ctrl+Y, Shift+Ctrl+Z Redo")
    L(K17, "  Ctrl+X               Cut")
    L(K18, "  Ctrl+C               Copy")
    L(K19, "  Ctrl+V               Paste")
    L(K20, "  Del                  Clear (the selection)")
    L(K21, "  Ctrl+A               Select all")
    L(K22, "  Alt+Up/Down          Move the line or block")
    L(K23, "  Shift+Alt+Up/Down    Copy the line or block")
    L(K24, "  Shift+Ctrl+K         Delete the line or block")
    L(K25, "  Tab                  Tab, or indent the block")
    L(K25B, "  Shift+Tab            Outdent the line or block")
    L(K26, "  Ins                  Insert / overtype")
    L(K27, "")
    L(K28, "SEARCH")
    L(K29, "  Ctrl+F               Find")
    L(K30, "  F3                   Find next")
    L(K31, "  Ctrl+H               Replace")
    L(K32, "")
    L(K33, "MOVEMENTS (with Shift: selection)")
    L(K34, "  Arrows               Character, line")
    L(K35, "  Ctrl+Left/Right      Previous / next word")
    L(K36, "  Ctrl+Up/Down         Start of previous / next line")
    L(K37, "  Home, End            Start / end of line")
    L(K38, "  PgUp, PgDn           Previous / next page")
    L(K39, "  Ctrl+Home, Ctrl+End  Start / end of text")
    L(K39B, "  Ctrl+G               Go to line")
    L(K39C, "  Shift+Ctrl+O         Go to function")
    L(K39D, "  F12                  Go to definition")
    L(K39F, "  Shift+F12            Go to references (calls)")
    L(K39E, "  Alt+Left             Go back")
    L(K40, "  Esc                  Cancels the selection")
    L(K41, "")
    L(K42, "DELETION")
    L(K43, "  Backspace, Del       Character (or selection)")
    L(K44, "  Ctrl+Backspace       Previous word")
    L(K45, "  Ctrl+Del             Next word")
    L(K46, "")
    L(K47, "MENUS AND HELP")
    L(K48, "  Alt, F10             Activates the menu bar")
    L(K49, "  Alt+F, E, V, S, R, H Opens a menu")
    L(K50, "  F1                   This list")
    L(K51, "  Ctrl+P               About CODE")
    L(K52, "  Ctrl+-               Zoom out (more lines)")
    L(K53, "  Shift+Ctrl+-         Zoom in (fewer lines)")
    { 0, 0, 0 }
};
