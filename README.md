# CODE: a "VS Code" for MS-DOS

CODE is a C source editor for real-mode, 16-bit MS-DOS, written in C
with **Microsoft C 6.0**. It builds and runs your programs with Microsoft or
Borland compilers without leaving the editor, and uses VS Code's keyboard shortcuts. It is based on
[ED](https://github.com/olivier256/ED) 5.0.2, from which it keeps the text
engine and the look of EDIT (MS-DOS 6.22).

![CODE showing build errors in the Output panel](docs/CODE_english.png)

## Features

- **Lines never wrap**: each line of text takes one screen row, and the view
  scrolls sideways.
- **C syntax highlighting** in `.C` and `.H` files: keywords, preprocessor
  directives, strings, numbers and comments, including multi-line ones.
- **Line numbers**, with the line and column in the status bar.
- **Whole-line editing**: move, copy, delete, indent and outdent lines or
  blocks.
- **Auto-indent**: Enter keeps the indentation of the previous line and, right
  after a `{`, adds the closing brace. Tabs are real tabs, shown 4 columns wide.
- **Build and run**: compiler messages and program output appear live in a panel
  at the bottom of the screen, where you can also type what the program asks for.
  F8 jumps from error to error. Programs that use graphics or `conio` get the
  whole screen.
- **Function comments**: rest the cursor on a function call, and the status bar
  shows the start of the function's comment: its Doxygen `@brief`, or its first
  sentence. It is looked up in the open file, in the headers included with
  quotes, then in the `.C` files of the directory.
- **Terminal**: F6 opens the real DOS command prompt in the same panel, in the
  file's directory. F6 again returns to the editor, Alt+Enter switches to full
  screen and `EXIT` closes it. The file is not saved first.
- **Problems**: errors and warnings, one per line. Warnings from files that were
  not recompiled stay in the list. F1 explains a message, using the help files of
  Microsoft C and MASM (`HELPFILES`).
- **Sticky Scroll**: the first line of the current function stays at the top of
  the text when it scrolls off the screen. View > Toggle Sticky Scroll turns it
  off.
- **Go to function**: Shift+Ctrl+O lists the functions of the file; type part of
  a name to filter the list.
- **Go to definition**: F12 finds a function in the `.C`, `.H` and `.ASM` files of
  the directory, and Shift+F12 lists its calls. Alt+Left goes back.
- **Last position**: when you come back to a file, the cursor is where you left
  it, even after quitting (`CODE.POS`).
- **Zoom**: 25, 28, 30, 34 or 50 lines on a VGA card, changed with Ctrl+- and
  Shift+Ctrl+- and remembered in `CODE.CFG`.
- **English and French interface**, and more languages by translating one text
  file.
- **From ED**: EDIT-style menus and dialogs, find and replace, multi-level undo
  and redo, verified saves, automatic backup, and large files in EMS memory.

![The terminal in the panel](docs/CODE_terminal.png)

## Getting started

Copy `CODE.EXE`, `CODE.CFG`, `LOCALE.EN` and `LOCALE.FR` to the same directory.
The interface is in English by default. For French, change this line in
`CODE.CFG`:

```
locale=FR
```

Then run:

```
CODE [file]
CODE /?
```

To add a language, copy `LOCALE.EN` to `LOCALE.xx`, translate it and set
`locale=xx`. Nothing needs to be recompiled.

## Keyboard shortcuts

| Key | Action |
|---|---|
| F9 | Build |
| Ctrl+F9 | Build if needed, then run |
| F8 / Shift+F8 | Next / previous error |
| Shift+Ctrl+M | Problems |
| F1 in the panel | Explanation of the error |
| F6 | Switch between the editor and the terminal |
| Ctrl+- / Shift+Ctrl+- | Zoom out / zoom in (more / fewer lines) |
| Ctrl+J | Show / hide the panel |
| Alt+Enter | Terminal: window or full screen |
| Shift+PgUp / Shift+PgDn | Terminal: scroll |
| Alt+Up / Alt+Down | Move the line or block |
| Shift+Alt+Up / Shift+Alt+Down | Copy the line or block |
| Shift+Ctrl+K | Delete the line or block |
| Tab / Shift+Tab | Indent / outdent the block |
| Ctrl+G | Go to line |
| Shift+Ctrl+O | Go to a function of the file |
| F12 | Go to the definition of the function under the cursor |
| Shift+F12 | List the calls to this function |
| Alt+Left | Go back |
| Ctrl+F / F3 / Ctrl+H | Find / find next / replace |
| Ctrl+Z / Ctrl+Y | Undo / redo |
| Ctrl+N / Ctrl+O / Ctrl+S | New / open / save |
| Ctrl+Q | Quit |
| Alt (left) or F10 | Menu bar |
| F1 | Full list of shortcuts |

An emulator or virtual machine may keep some key combinations for itself. Every
command is also in the menus, and `KEYS.EXE` shows which keys DOS receives.
In DOSBox, Ctrl+F9 closes DOSBox: use the Run menu instead. DOSBox's built-in
command prompt cannot run in the panel, so the terminal is always full screen there.

## How building works

F9 saves the file if it has changed, then runs the first of these that applies
in the file's directory:

1. `MAKE.BAT`, if there is one;
2. `MAKE` (Borland) or `NMAKE` (Microsoft), if there is a `MAKEFILE`;
3. `TCC`, or `CL` if there is no `TCC`, on the current `.C` file.

`NMAKE` is used when the `MAKEFILE` mentions `cl` or `nmake` before `tcc` or
`bcc`; a `# nmake` comment on the first line is enough. `NMK` replaces
`NMAKE` when it is in the `PATH`, because it leaves more memory to `CL`.

**Rebuild All**, in the Run menu, also rebuilds what is up to date: it runs `NMAKE`
with `/a` and `MAKE` with `-B`, which the `MAKE` of Turbo C 2.0 does not have.
`MAKE.BAT` gets `/a` as its first parameter.

These tools must be in the `PATH`. Any compiler can be used through
`MAKE.BAT` or a `MAKEFILE`, but only Borland and Microsoft error messages are
recognized for highlighting and F8.

Ctrl+F9 runs the `.EXE` with the same name as the file. If there is none and the
directory has a `MAKE.BAT` or a `MAKEFILE`, it runs the most recent `.EXE`. The
program runs in the Output panel. If it sets a video mode or uses `conio`, it gets
the whole screen. A program that writes to video memory without ever calling the
BIOS cannot be detected: it draws over CODE, which repaints its screen afterwards.

## Compiling CODE

You need Microsoft C 6.0 with its medium model library for the 8087
(`MLIBC7.LIB`), and MASM 6.0 for `CAP.ASM`. In the source directory:

```
nmk
```

`NMK` comes with both products and leaves more memory to the compiler than
`NMAKE`. `PATH` must contain the `BIN` and `BINB` directories of C 6.0 and the
`BIN` directory of MASM; `INCLUDE` and `LIB` must be set as the installer asks.
CODE does no floating-point math and does not need a coprocessor. Versions up to
0.14.1 were built with Turbo C 2.0 and Turbo Assembler.

The sources use CRLF line endings and code page 850, as under DOS.

## Source files

| File | Role |
|---|---|
| `CODE.C` | Main loop, commands, undo, find and replace |
| `CODE.H` | Shared declarations, colors, key and command codes |
| `BUF.C` | Text storage in 16 KB blocks (EMS or conventional memory) |
| `LAY.C` | Line display and column computation |
| `SYN.C` | C syntax highlighting |
| `DOC.C` | Comment of the function under the cursor |
| `SCR.C` | Direct writes to video memory |
| `KBD.C` | Keyboard (BIOS), HLT while idle, shortcut table |
| `MNU.C` | Menu bar and drop-down menus |
| `DLG.C` | Dialog boxes |
| `FDL.C` | Open and Save As dialogs |
| `FIO.C` | Loading, verified saving, automatic backup |
| `PRG.C` | Build, run, error message recognition |
| `EXEC.C` | Launching programs and collecting their output |
| `CAP.ASM` | Sends what the program prints to the panel (INT 21h, INT 10h) |
| `OUT.C` | Output panel |
| `PROB.C` | Problems panel |
| `HLP.C` | Reads the Microsoft help files (`.HLP`) |
| `LOC.H`, `LOC.C` | Interface texts and language selection |
| `LOC_EN.C` | English texts built into the program |
| `LOCALE.EN`, `LOCALE.FR` | Language files |
| `CFG.C`, `CODE.CFG` | Settings |
| `FUN.C` | Go to function |
| `STK.C` | Sticky Scroll |
| `POS.C` | Last position in each file |
| `MSC.C`, `MSC.H` | DOS functions missing from Microsoft C |
| `KEYS.C` | `KEYS.EXE`: shows the keys DOS receives |
| `TEST.C` | Engine test bench (`MAKETEST.BAT`) |

## Linux test bench

[`banc-linux/`](banc-linux/) compiles the real sources with gcc, using a scripted
keyboard and screen captures:

```
cd banc-linux
./build.sh
./edhost DISK scenarios/coloration.txt CAPTURES DEMO.C
python3 snap.py CAPTURES/*.bin
```

`DISK` is a directory containing `C/WORK/`, which stands for `C:\WORK` under DOS.
`alea.py` generates random scenarios, during which the editor checks its own state
and that of the syntax highlighting at every screen update.

## More documentation

[LISEZMOI.TXT](LISEZMOI.TXT) is the full manual, and [VERSION.TXT](VERSION.TXT)
the change history. Both are in French, as are the comments in the sources.
