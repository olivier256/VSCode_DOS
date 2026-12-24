/* Remplace EXEC.C et CAP.ASM : fait semblant de compiler et d'executer.
   La "compilation" affiche C/WORK/TCC.TXT s'il existe. */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "stub/dos.h"
#include "src/code.h"
#include "stub/hostfs.h"

int exe_enter(char *dir) { (void)dir; return 1; }
void exe_leave(void) { }

static int build(char *prog, char *arg)
{
    char b[256];
    int fd = open("C:\\WORK\\TCC.TXT", O_RDONLY), n, i;

    out_puts("(banc) "); out_puts(prog);
    if (arg) { out_puts(" "); out_puts(arg); }
    out_putc('\n');
    if (fd < 0) return 0;
    while ((n = read(fd, b, sizeof b)) > 0)
        for (i = 0; i < n; i++) out_putc((unsigned char)b[i]);
    close(fd);
    out_newline();
    return 1;
}

int exe_term(void) { out_puts("C:\\>"); return 1; }
void exe_where(char *b) { strcpy(b, "C:\\"); }
static int run(void)
{
    int i;
    char t[20];

    for (i = 0; i < 1500; i++) {
        out_puts("ligne ");
        utos((unsigned long)i, t);
        out_puts(t);
        out_puts(i % 7 ? "\r\n" : "\t|\t|\r\n");
    }
    return 0;
}

int exe_window(char *prog, char *arg, int shell, int full)
{
    (void)shell;
    return full ? run() : build(prog, arg);
}

/* PATH : TCC et MAKE */
char *searchpath(const char *f)
{
    return *f == 'T' || *f == 'M' ? (char *)f : 0;
}
