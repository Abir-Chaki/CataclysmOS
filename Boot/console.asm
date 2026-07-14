; ==========================================================
; Cataclysm Boot Manager
; Console Library
; ==========================================================

; ----------------------------------------------------------
; putc
; AL = character
; ----------------------------------------------------------

putc:

    push ax
    push bx

    mov ah,0Eh
    mov bh,0
    mov bl,07h
    int 10h

    pop bx
    pop ax
    ret

; ----------------------------------------------------------
; puts
; DS:SI -> string
; ----------------------------------------------------------

puts:

.next:
    lodsb
    test al,al
    jz .done
    call putc
    jmp .next

.done:
    ret

; ----------------------------------------------------------
; newline
; ----------------------------------------------------------

newline:

    push ax

    mov al,13
    call putc

    mov al,10
    call putc

    pop ax
    ret

; ----------------------------------------------------------
; clear_screen
; ----------------------------------------------------------

clear_screen:

    push ax
    push bx
    push cx
    push dx

    mov ax,0600h
    mov bh,07h
    mov cx,0000h
    mov dx,184Fh
    int 10h

    mov ah,02h
    xor bx,bx
    xor dx,dx
    int 10h

    pop dx
    pop cx
    pop bx
    pop ax
    ret

; ----------------------------------------------------------
; wait_key
; ----------------------------------------------------------

wait_key:

    xor ah,ah
    int 16h
    ret

; ----------------------------------------------------------
; print_space
; ----------------------------------------------------------

print_space:

    push ax
    mov al,' '
    call putc
    pop ax
    ret

; ----------------------------------------------------------
; print_tab
; ----------------------------------------------------------

print_tab:

    call print_space
    call print_space
    call print_space
    call print_space
    ret

; ----------------------------------------------------------
; print_separator
; ----------------------------------------------------------

print_separator:

    push ax
    push cx

    mov al,'-'
    mov cx,40

.loop:
    call putc
    loop .loop

    call newline

    pop cx
    pop ax
    ret

; ==========================================================
; PrintHexNibble
;
; AL = value 0-15
; ==========================================================

PrintHexNibble:

    and al,0Fh
    cmp al,9
    jbe .digit

    add al,7

.digit:
    add al,'0'
    call putc
    ret

; ==========================================================
; PrintHex8
;
; AL = byte
; ==========================================================

PrintHex8:

    push ax

    mov ah,al

    shr al,4
    call PrintHexNibble

    mov al,ah
    call PrintHexNibble

    pop ax
    ret

; ==========================================================
; PrintHex16
;
; AX = word
; ==========================================================

PrintHex16:

    push ax

    xchg ah,al
    call PrintHex8

    pop ax
    call PrintHex8
    ret

; ==========================================================
; PrintHex32
;
; DX:AX = dword
; ==========================================================

PrintHex32:

    push dx
    push ax

    mov ax,dx
    call PrintHex16

    pop ax
    call PrintHex16

    pop dx
    ret