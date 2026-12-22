; CAP.ASM - Copie de ce qu'un programme affiche (INT 21h)
;
; Pendant l'execution d'un programme (Ctrl+F9), INT 21h passe par ici :
; le DOS fait son travail comme d'habitude, et ce qui part vers la
; sortie standard ou d'erreur est aussi copie dans un tampon, ainsi que
; ce que l'utilisateur tape en reponse. CODE l'affiche ensuite dans le
; panneau Sortie. Rien n'est affiche ni alloue ici : on ne fait que
; copier des octets.
;
; Le tampon est circulaire (CAPSZ octets) : on garde la fin.
;
; Fonctions suivies : 01h (touche avec echo), 02h et 06h (caractere),
; 09h (chaine finie par $), 3Fh sur le descripteur 0 (saisie), 40h sur
; les descripteurs 1 et 2. Ce qui est ecrit directement en memoire video
; ou par le BIOS n'est pas vu.
;
;   void cap_start(unsigned seg);   commence (seg : tampon de CAPSZ octets)
;   void cap_stop(void);            remet l'INT 21h d'origine
;   unsigned long cap_count(void);  octets copies depuis cap_start()
;   void cap_int23(void);           gestionnaire de Ctrl+C : abandon

        .MODEL  MEDIUM
        .CODE

CAPSZ   EQU     16384                   ; puissance de 2, comme dans EXEC.C

        PUBLIC  _cap_start, _cap_stop, _cap_count, _cap_int23

old21   DD      0                       ; INT 21h d'origine
bufseg  DW      0                       ; segment du tampon
pos     DW      0                       ; prochain octet
totlo   DW      0                       ; octets copies
tothi   DW      0

; Copie AL dans le tampon. Ne modifie que les indicateurs.
putc    PROC    NEAR
        push    bx
        push    es
        mov     es, cs:bufseg
        mov     bx, cs:pos
        mov     es:[bx], al
        inc     bx
        and     bx, CAPSZ - 1
        mov     cs:pos, bx
        add     cs:totlo, 1
        adc     cs:tothi, 0
        pop     es
        pop     bx
        ret
putc    ENDP

; Copie les CX octets en DS:DX.
putn    PROC    NEAR
        jcxz    pn9
        push    ax
        push    cx
        push    si
        cld
        mov     si, dx
pn1:    lodsb
        call    putc
        loop    pn1
        pop     si
        pop     cx
        pop     ax
pn9:    ret
putn    ENDP

; ------------------------------------------------- INT 21h
new21   PROC    FAR
        pushf
        cmp     ah, 40h
        je      wr
        cmp     ah, 02h
        je      c2
        cmp     ah, 09h
        je      s9
        cmp     ah, 06h
        je      c6
        cmp     ah, 3Fh
        je      rd
        cmp     ah, 01h
        je      r1
pass:   popf
        jmp     DWORD PTR cs:[old21]

c6:     cmp     dl, 0FFh                ; 06h, DL = FFh : lecture
        je      pass
c2:     push    ax
        mov     al, dl
        call    putc
        pop     ax
        jmp     pass

wr:     cmp     bx, 1
        je      wr1
        cmp     bx, 2
        jne     pass
wr1:    call    putn
        jmp     pass

s9:     push    ax
        push    si
        cld
        mov     si, dx
s91:    lodsb
        cmp     al, '$'
        je      s92
        call    putc
        jmp     s91
s92:    pop     si
        pop     ax
        jmp     pass

; Lectures : le DOS d'abord, puis on copie ce qui a ete tape
rd:     or      bx, bx
        jne     pass
        popf
        pushf
        call    DWORD PTR cs:[old21]
        pushf
        jc      rd9
        push    cx
        mov     cx, ax
        call    putn
        pop     cx
rd9:    popf
        sti
        ret     2                       ; garde les indicateurs du DOS

r1:     popf
        pushf
        call    DWORD PTR cs:[old21]
        pushf
        call    putc
        popf
        sti
        ret     2
new21   ENDP

; ------------------------------------------------- appels depuis le C
; (modele medium : appels lointains, premier argument en [bp + 6])
_cap_start PROC FAR
        push    bp
        mov     bp, sp
        mov     ax, [bp + 6]
        mov     cs:bufseg, ax
        xor     ax, ax
        mov     cs:pos, ax
        mov     cs:totlo, ax
        mov     cs:tothi, ax
        push    es
        mov     ax, 3521h
        int     21h
        mov     WORD PTR cs:old21, bx
        mov     WORD PTR cs:old21 + 2, es
        pop     es
        push    ds
        push    cs
        pop     ds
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
        pop     ds
        ret
_cap_stop ENDP

_cap_count PROC FAR
        mov     ax, cs:totlo
        mov     dx, cs:tothi
        ret
_cap_count ENDP

; Ctrl+C dans un programme lance par CODE : retour lointain avec la
; retenue a 1, ce qui demande au DOS d'abandonner le programme
_cap_int23 PROC FAR
        stc
        ret
_cap_int23 ENDP

        END
