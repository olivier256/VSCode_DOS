; CAP.ASM - Affichage d'un programme dans le panneau Sortie
;
; Pendant l'execution d'un programme (EXEC.C, exe_window), INT 21h et
; INT 10h passent par ici.
;
; Tant que le programme est dans le panneau (win = 1), ce qu'il affiche
; sur la console par le DOS ne va pas a l'ecran : on le donne a
; con_write(), qui le garde et le dessine. Les saisies, elles, sont faites
; par le DOS, dont l'echo suit le curseur, place dans le panneau ; on
; donne ensuite a con_write() ce qui a ete tape.
;
; Si le programme appelle lui-meme le BIOS video pour changer de mode,
; effacer, placer le curseur..., il compte sur l'ecran entier : con_event
; le lui laisse, win passe a 0, et le DOS affiche a nouveau. On continue
; a copier ce qu'il affiche. (Les appels venant du DOS lui-meme se
; reconnaissent a son indicateur "InDOS".)
;
; Fonctions suivies : 01h (touche avec echo), 02h et 06h (caractere),
; 09h (chaine finie par $), 0Ah et 3Fh (saisie), 40h (ecriture). Une sortie
; redirigee vers un fichier n'est pas touchee. Ce qui est ecrit
; directement en memoire video n'est pas vu.
;
; Terminal (term = 1) : le programme est COMMAND.COM. On le reconnait, lui
; et non ce qu'il lance, a son PSP. Quand il attend une commande (0Ah, ou
; DOSKEY par l'INT 2Fh, AX = 4810h), prompt vaut 1 : le DOS ou DOSKEY gerent
; la ligne directement a l'ecran, sans nous, et INT 16h guette les touches
; de CODE :
;   F6          quitter en gardant la fenetre : on fait "taper" EXIT
;   Ctrl+J      pareil, et la fenetre se cache
;   Alt+Entree  fenetre / plein ecran
;   Maj+PgPrec, Maj+PgSuiv  revoir ce qui a defile
; L'effacement de l'ecran par CLS est traduit en effacement de la fenetre.
;
; con_write() et con_event() ne doivent pas appeler le DOS. Elles tournent
; sur leur propre pile, dans le segment de donnees de CODE : le C du
; modele medium suppose SS = DS. Il faut compiler sans controle de la pile
; (/Gs), qui croirait a un debordement.
;
;   void cap_start(char *stk, int full, int term);
;                       commence (stk : haut de la pile ; full : plein ecran
;                       permis aux programmes)
;   int  cap_stop(void);            remet les vecteurs ; bit 0 : le programme
;                                   a tout l'ecran ; bit 1 : quitte par F6
;   void cap_int23(void);           gestionnaire de Ctrl+C : abandon

        .MODEL  MEDIUM
        EXTRN   _con_write:FAR, _con_event:FAR
                                        ; (hors de .CODE : autre segment)
        .CODE

        PUBLIC  _cap_start, _cap_stop, _cap_int23

old21   DD      0                       ; vecteurs d'origine
old10   DD      0
old16   DD      0
old2f   DD      0
indos   DD      0                       ; indicateur InDOS
cds     DW      0                       ; segment de donnees de CODE
cstk    DW      0                       ; haut de la pile privee
psp_ss  DW      0                       ; pile du programme
psp_sp  DW      0
eoff    DW      0                       ; arguments de con_write
eseg    DW      0
ecnt    DW      0
eforce  DW      0
win     DB      0                       ; dans le panneau
canfull DB      0
busy    DB      0                       ; dans con_write ou con_event
chr     DB      0
ev      DW      0                       ; argument de con_event
shpsp   DW      0FFFFh                  ; PSP du shell ; 0 : pas encore vu,
                                        ; 0FFFFh : pas de terminal
cpsp    DW      0                       ; PSP de CODE
prompt  DB      0                       ; le shell attend une commande
scrl    DB      0                       ; on regarde plus haut
mute    DB      0                       ; F6 : on ne montre plus rien
req     DB      0
qpos    DW      0                       ; touches a "taper" : position...
qlen    DW      0                       ; ...et fin, 0 s'il n'y en a pas
keys    DW      011Bh, 1265h, 2D78h, 1769h, 1474h, 1C0Dh        ; Echap exit

EV_FULL   EQU   1                       ; comme dans EXEC.C
EV_PROMPT EQU   2
EV_CLS    EQU   3
EV_ZOOM   EQU   4
EV_UP     EQU   5
EV_DOWN   EQU   6
EV_LIVE   EQU   7
EV_BREAK  EQU   8
EV_EXIT   EQU   9
EV_LOST   EQU   10
EV_BACK   EQU   11
EV_HIDE   EQU   12

; Passe sur la pile privee ; toCODE et toPROG vont par deux, dans la
; meme procedure. Tous les registres sont gardes.
toCODE  MACRO
        mov     cs:busy, 1
        push    ax
        push    bx
        push    cx
        push    dx
        push    si
        push    di
        push    bp
        push    ds
        push    es
        mov     cs:psp_ss, ss
        mov     cs:psp_sp, sp
        cli
        mov     ss, cs:cds
        mov     sp, cs:cstk
        sti
        cld
        mov     ds, cs:cds
        ENDM

toPROG  MACRO
        cli
        mov     ss, cs:psp_ss
        mov     sp, cs:psp_sp
        sti
        pop     es
        pop     ds
        pop     bp
        pop     di
        pop     si
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        mov     cs:busy, 0
        ENDM

; con_write(eseg:eoff, ecnt, eforce)
emit    PROC    NEAR
        toCODE
        push    cs:eforce
        push    cs:ecnt
        push    cs:eseg
        push    cs:eoff
        call    _con_write
        toPROG
        ret
emit    ENDP

; con_event(ev)
event   PROC    NEAR
        toCODE
        push    cs:ev
        call    _con_event
        toPROG
        ret
event   ENDP

; Le programme en cours est-il le shell ? ZF = 1 si oui. Garde les
; registres.
atshell PROC    NEAR
        push    ax
        push    bx
        mov     ah, 51h
        pushf
        call    DWORD PTR cs:[old21]
        cmp     bx, cs:shpsp
        pop     bx
        pop     ax
        ret
atshell ENDP

; Le shell va lire une commande
begin   PROC    NEAR
        mov     cs:ev, EV_PROMPT
        call    event
        mov     cs:win, 1
        mov     cs:scrl, 0
        mov     cs:prompt, 1
        cmp     cs:mute, 0              ; F6 : EXIT n'a pas pris (Echap n'a
        je      bg9                     ; pas efface la ligne), on le retape
        mov     cs:qpos, 2
        mov     cs:qlen, 12
bg9:    ret
begin   ENDP

; Le caractere AL
emitc   PROC    NEAR
        mov     cs:chr, al
        mov     cs:eoff, OFFSET chr
        mov     cs:eseg, cs
        mov     cs:ecnt, 1
        call    emit
        ret
emitc   ENDP

; BX : descripteur, AL : 82h (sortie) ou 81h (entree). ZF = 1 si c'est la
; console. Garde les registres.
iscon   PROC    NEAR
        push    ax
        push    dx
        push    ax
        mov     ax, 4400h
        pushf
        call    DWORD PTR cs:[old21]
        pop     ax
        jc      ic1
        and     dl, al
        cmp     dl, al
        jmp     SHORT ic2
ic1:    or      sp, sp                  ; ZF = 0
ic2:    pop     dx
        pop     ax
        ret
iscon   ENDP

; Meme chose pour la sortie standard (descripteur 1) et l'entree (0)
stdout_ PROC    NEAR
        push    ax
        push    bx
        mov     bx, 1
        mov     al, 82h
        call    iscon
        pop     bx
        pop     ax
        ret
stdout_ ENDP

stdin_  PROC    NEAR
        push    ax
        push    bx
        xor     bx, bx
        mov     al, 81h
        call    iscon
        pop     bx
        pop     ax
        ret
stdin_  ENDP

; ------------------------------------------------- INT 21h
new21   PROC    FAR
        pushf
        cmp     cs:busy, 0
        jne     pass0
        cmp     cs:shpsp, 0
        jne     m1
        push    ax                      ; premier appel d'un autre programme
        push    bx                      ; que CODE : c'est le shell
        mov     ah, 51h
        pushf
        call    DWORD PTR cs:[old21]
        cmp     bx, cs:cpsp
        je      m0
        mov     cs:shpsp, bx
m0:     pop     bx
        pop     ax
m1:     cmp     cs:win, 1
        je      m2
        cmp     cs:shpsp, 0FFFFh
        je      m2
        call    atshell                 ; le programme qui avait tout l'ecran
        jne     m2                      ; est fini
        mov     cs:ev, EV_BACK
        call    event
        mov     cs:win, 1
m2:     cmp     cs:prompt, 1
        jne     n0
        cmp     ah, 0Ch
        jbe     pass0                   ; DOSKEY affiche ou lit
        mov     cs:prompt, 0            ; saisie abandonnee (Ctrl+Pause)
        mov     cs:ev, EV_LOST
        call    event
        jmp     SHORT n0
pass0:  popf
        jmp     DWORD PTR cs:[old21]
n0:
        cmp     ah, 40h
        jne     n1
        jmp     wr
n1:     cmp     ah, 02h
        jne     n2
        jmp     c2
n2:     cmp     ah, 09h
        jne     n3
        jmp     s9
n3:     cmp     ah, 06h
        jne     n4
        jmp     c6
n4:     cmp     ah, 3Fh
        jne     n5
        jmp     rd
n5:     cmp     ah, 0Ah
        jne     n6
        jmp     ra
n6:     cmp     ah, 01h
        jne     n7
        jmp     r1
n7:     cmp     ah, 0Ch
        je      rc
pass:   popf
        jmp     DWORD PTR cs:[old21]

; 0Ch : vide le tampon du clavier, puis fait la lecture AL
rc:     cmp     al, 01h
        je      rc1
        cmp     al, 0Ah
        jne     pass
rc1:    push    ax
        mov     ax, 0C00h
        pushf
        call    DWORD PTR cs:[old21]
        pop     ax
        mov     ah, al
        jmp     n5

; Un caractere : 06h avec DL = FFh est une lecture
c6:     cmp     dl, 0FFh
        je      pass
c2:     call    stdout_
        jne     pass
        push    ax
        mov     al, dl
        mov     cs:eforce, 0
        call    emitc
        pop     ax
        cmp     cs:win, 1
        jne     pass
        mov     al, dl
        popf
        iret

s9:     call    stdout_
        jne     pass
        push    cx
        push    si
        mov     si, dx
        xor     cx, cx
s91:    cmp     BYTE PTR [si], '$'
        je      s92
        inc     si
        inc     cx
        jnz     s91
s92:    pop     si
        mov     cs:eforce, 0
        mov     cs:eoff, dx
        mov     cs:eseg, ds
        mov     cs:ecnt, cx
        pop     cx
        call    emit
        cmp     cs:win, 1
        jne     pass
        mov     al, '$'
        popf
        iret

wr:     jcxz    pass
        push    ax
        mov     al, 82h
        call    iscon
        pop     ax
        je      wr0
        jmp     pass
wr0:    mov     cs:eforce, 0
        mov     cs:eoff, dx
        mov     cs:eseg, ds
        mov     cs:ecnt, cx
        call    emit
        cmp     cs:win, 1
        je      wr1
        jmp     pass
wr1:    popf
        mov     ax, cx
        push    bp
        mov     bp, sp
        and     BYTE PTR [bp + 6], 0FEh ; pas d'erreur
        pop     bp
        iret

; Lectures : le DOS d'abord, puis ce qui a ete tape
rd:     push    ax
        mov     al, 81h
        call    iscon
        pop     ax
        je      rd1
        jmp     pass
rd1:    popf
        pushf
        call    DWORD PTR cs:[old21]
        pushf
        jc      rd9
        or      ax, ax
        jz      rd9
        mov     cs:eforce, 1
        mov     cs:eoff, dx
        mov     cs:eseg, ds
        mov     cs:ecnt, ax
        call    emit
rd9:    popf
        sti
        ret     2                       ; garde les indicateurs du DOS

ra:     call    stdin_
        je      ra1
        jmp     pass
ra1:    mov     cs:eforce, 1
        call    atshell
        jne     ra2
        call    begin
        mov     cs:eforce, 2
ra2:    popf
        pushf
        call    DWORD PTR cs:[old21]
        pushf
        mov     cs:prompt, 0
        call    typed
        popf
        sti
        ret     2

; Donne a con_write la ligne saisie dans le tampon DS:DX (0Ah)
typed   PROC    NEAR
        push    ax
        push    bx
        mov     bx, dx                  ; [1] : longueur, [2] : le texte
        xor     ax, ax
        mov     al, [bx + 1]
        inc     ax                      ; avec le retour chariot
        mov     cs:ecnt, ax
        inc     bx
        inc     bx
        mov     cs:eoff, bx
        mov     cs:eseg, ds
        pop     bx
        pop     ax
        call    emit
        ret
typed   ENDP

r1:     call    stdin_
        je      r11
        jmp     pass
r11:    popf
        pushf
        call    DWORD PTR cs:[old21]
        pushf
        mov     cs:eforce, 1
        call    emitc
        popf
        sti
        ret     2
new21   ENDP

; ------------------------------------------------- INT 10h
new10   PROC    FAR
        pushf
        cmp     cs:busy, 0
        jne     p10
        cmp     cs:mute, 0
        jne     u10
        cmp     cs:prompt, 0
        jne     p10
        cmp     cs:win, 1
        jne     p10
        push    ds
        push    bx
        lds     bx, cs:indos
        cmp     BYTE PTR [bx], 0        ; appel du DOS pour lui-meme ?
        pop     bx
        pop     ds
        je      s10
p10:    popf
        jmp     DWORD PTR cs:[old10]

; Apres F6 : l'echo de EXIT n'est pas montre
u10:    cmp     ah, 02h
        je      i10
        cmp     ah, 06h
        je      i10
        cmp     ah, 09h
        je      i10
        cmp     ah, 0Ah
        je      i10
        cmp     ah, 0Eh
        jne     p10
i10:    popf
        iret

s10:    call    atshell
        jne     s11
        cmp     ah, 02h                 ; le shell : CLS seulement
        je      i10
        cmp     ah, 00h
        je      c10
        cmp     ah, 06h
        je      c11
        cmp     ah, 07h
        jne     p10
c11:    cmp     al, 0
        jne     p10
c10:    mov     cs:ev, EV_CLS
        call    event
        jmp     i10

s11:    cmp     cs:canfull, 1
        jne     p10
        cmp     ah, 00h                 ; mode
        je      t10
        cmp     ah, 02h                 ; curseur
        je      t10
        cmp     ah, 4Fh                 ; VESA
        je      t10
        cmp     ah, 13h                 ; chaine
        je      t10
        cmp     ah, 05h                 ; page, defilement, caracteres, 0Fh :
        jb      p10                     ; mode courant (debut de conio)
        cmp     ah, 0Fh
        ja      p10
        cmp     ah, 08h
        je      p10
t10:    mov     cs:win, 0
        mov     cs:ev, EV_FULL
        call    event
        jmp     p10
new10   ENDP

; ------------------------------------------------- INT 2Fh
; AX = 4810h : le shell demande une ligne a DOSKEY (tampon DS:DX). Sans
; DOSKEY, AX revient tel quel et le shell appelle la fonction 0Ah.
new2f   PROC    FAR
        pushf
        cmp     ax, 4810h
        jne     p2f
        cmp     cs:busy, 0
        jne     p2f
        call    atshell
        je      s2f
p2f:    popf
        jmp     DWORD PTR cs:[old2f]
s2f:    call    begin
        popf
        pushf
        call    DWORD PTR cs:[old2f]
        mov     cs:prompt, 0
        or      ax, ax
        jnz     e2f
        mov     cs:eforce, 2
        call    typed
e2f:    iret
new2f   ENDP

; ------------------------------------------------- INT 16h
; Si Alt+Entree attend dans le tampon du clavier, la retire et bascule. Il
; faut passer avant le DOS : quand il lit par les fonctions 00h et 01h, et
; non 10h et 11h, le BIOS jette cette touche sans rien dire. Change AX.
altent  PROC    NEAR
        push    ds
        mov     ax, 40h
        mov     ds, ax
        test    BYTE PTR ds:[96h], 10h  ; clavier etendu ?
        pop     ds
        jz      ae9
ae1:    mov     ah, 11h
        pushf
        call    DWORD PTR cs:[old16]
        jz      ae9
        cmp     ax, 1C00h
        jne     ae9
        mov     ah, 10h
        pushf
        call    DWORD PTR cs:[old16]
        mov     cs:ev, EV_ZOOM
        mov     cs:scrl, 0
        call    event
        jmp     ae1
ae9:    ret
altent  ENDP

new16   PROC    FAR
        pushf
        cmp     cs:busy, 0
        jne     p16
        cmp     cs:qlen, 0
        jne     f16
        cmp     cs:prompt, 1
        jne     p16
        cmp     ah, 00h
        je      r16
        cmp     ah, 10h
        je      r16
        cmp     ah, 01h
        je      w16
        cmp     ah, 11h
        je      w16
p16:    popf
        jmp     DWORD PTR cs:[old16]

; Touches que l'on fait semblant de taper
f16:    push    bx
        mov     bx, cs:qpos
        cmp     ah, 00h
        je      f161
        cmp     ah, 10h
        je      f161
        cmp     ah, 01h
        je      f162
        cmp     ah, 11h
        je      f162
        pop     bx
        jmp     p16
f161:   mov     ax, cs:keys[bx]
        inc     bx
        inc     bx
        mov     cs:qpos, bx
        cmp     bx, cs:qlen
        jb      f163
        mov     cs:qlen, 0
f163:   pop     bx
        popf
        iret
f162:   mov     ax, cs:keys[bx]         ; ZF = 0 : une touche attend
        pop     bx
        popf
        or      sp, sp
        sti
        ret     2

; Une touche attend-elle ?
w16:    popf
        mov     cs:req, ah
        call    altent
        mov     ah, cs:req
        jmp     DWORD PTR cs:[old16]

; Lecture : on attend la touche nous-memes, pour voir Alt+Entree
r16:    popf
        mov     cs:req, ah
r161:   call    altent
        mov     ah, cs:req
        or      ah, 01h
        pushf
        call    DWORD PTR cs:[old16]
        jnz     r164
        sti
        hlt
        jmp     r161
r164:   mov     ah, cs:req
        pushf
        call    DWORD PTR cs:[old16]
        cmp     ax, 4000h               ; F6
        jne     r163
        jmp     k_f6
r163:
        cmp     al, 03h                 ; Ctrl+C
        je      k_brk
        cmp     al, 0Ah                 ; Ctrl+J, et non Ctrl+Entree
        jne     r165
        cmp     ah, 1Ch
        je      r165
        cmp     ah, 0E0h
        je      r165
        jmp     k_j
r165:
        cmp     al, 0E0h                ; PgPrec, PgSuiv du bloc gris
        je      r162
        cmp     al, 0
        jne     k_oth
r162:   cmp     ah, 49h
        je      k_pg
        cmp     ah, 51h
        jne     k_oth
k_pg:   push    ds                      ; avec Maj ?
        push    bx
        mov     bx, 40h
        mov     ds, bx
        test    BYTE PTR ds:[17h], 3
        pop     bx
        pop     ds
        jz      k_oth
        mov     cs:ev, EV_UP
        cmp     ah, 49h
        je      k_pg1
        mov     cs:ev, EV_DOWN
k_pg1:  mov     cs:scrl, 1
        call    event
        jmp     r161
k_oth:  cmp     cs:scrl, 0              ; toute autre touche : retour en bas
        je      k_ret
        mov     cs:scrl, 0
        mov     cs:ev, EV_LIVE
        call    event
k_ret:  iret
k_brk:  mov     cs:prompt, 0            ; le DOS abandonne la saisie sans
        mov     cs:ev, EV_BREAK         ; revenir a l'appelant
        call    event
        iret
k_j:    mov     cs:ev, EV_HIDE
        jmp     SHORT k_f61
k_f6:   mov     cs:ev, EV_EXIT
k_f61:  call    event
        mov     cs:mute, 1
        mov     cs:qpos, 0
        mov     cs:qlen, 12
        push    bx                      ; la premiere touche
        mov     bx, cs:qpos
        mov     ax, cs:keys[bx]
        inc     bx
        inc     bx
        mov     cs:qpos, bx
        pop     bx
        iret
new16   ENDP

; ------------------------------------------------- appels depuis le C
; (modele medium : appels lointains, premier argument en [bp + 6])
_cap_start PROC FAR
        push    bp
        mov     bp, sp
        mov     ax, [bp + 6]
        mov     cs:cstk, ax
        mov     ax, [bp + 8]
        mov     cs:canfull, al
        mov     cs:cds, ds
        mov     cs:busy, 0
        mov     cs:win, 1
        mov     cs:prompt, 0
        mov     cs:mute, 0
        mov     cs:qlen, 0
        mov     ax, [bp + 10]           ; terminal : 0, sinon 0FFFFh
        neg     ax
        cmc
        sbb     ax, ax
        mov     cs:shpsp, ax
        mov     ah, 51h
        int     21h
        mov     cs:cpsp, bx
        push    es
        mov     ah, 34h
        int     21h
        mov     WORD PTR cs:indos, bx
        mov     WORD PTR cs:indos + 2, es
        mov     ax, 3510h
        int     21h
        mov     WORD PTR cs:old10, bx
        mov     WORD PTR cs:old10 + 2, es
        mov     ax, 3516h
        int     21h
        mov     WORD PTR cs:old16, bx
        mov     WORD PTR cs:old16 + 2, es
        mov     ax, 352Fh
        int     21h
        mov     WORD PTR cs:old2f, bx
        mov     WORD PTR cs:old2f + 2, es
        mov     ax, 3521h
        int     21h
        mov     WORD PTR cs:old21, bx
        mov     WORD PTR cs:old21 + 2, es
        pop     es
        push    ds
        push    cs
        pop     ds
        mov     dx, OFFSET new10
        mov     ax, 2510h
        int     21h
        mov     dx, OFFSET new16
        mov     ax, 2516h
        int     21h
        mov     dx, OFFSET new2f
        mov     ax, 252Fh
        int     21h
        mov     dx, OFFSET new21
        mov     ax, 2521h
        int     21h
        pop     ds
        pop     bp
        ret
_cap_start ENDP

_cap_stop PROC  FAR
        push    ds
        lds     dx, cs:old21
        mov     ax, 2521h
        int     21h
        lds     dx, cs:old10
        mov     ax, 2510h
        int     21h
        lds     dx, cs:old16
        mov     ax, 2516h
        int     21h
        lds     dx, cs:old2f
        mov     ax, 252Fh
        int     21h
        pop     ds
        mov     al, cs:mute
        shl     al, 1
        inc     al
        sub     al, cs:win
        cbw
        ret
_cap_stop ENDP

; Ctrl+C dans un programme lance par CODE : retour lointain avec la
; retenue a 1, ce qui demande au DOS d'abandonner le programme
_cap_int23 PROC FAR
        stc
        ret
_cap_int23 ENDP

        END
