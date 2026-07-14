; ==========================================================
; Cataclysm Boot Manager
; String Library
; ==========================================================

; ----------------------------------------------------------
; strlen
;
; Input:
;   DS:SI -> String
;
; Returns:
;   AX = Length
; ----------------------------------------------------------

strlen:

    push si

    xor ax,ax

.loop:
    cmp byte [si],0
    je .done

    inc si
    inc ax
    jmp .loop

.done:
    pop si
    ret


; ----------------------------------------------------------
; strcmp
;
; Compare two null-terminated strings.
;
; Input:
;   DS:SI -> String 1
;   ES:DI -> String 2
;
; Returns:
;   AX = 0  Equal
;   AX = 1  Different
; ----------------------------------------------------------

strcmp:

    push si
    push di

.loop:

    mov al,[si]
    mov ah,[es:di]

    cmp al,ah
    jne .diff

    test al,al
    jz .equal

    inc si
    inc di
    jmp .loop

.equal:

    xor ax,ax
    jmp .done

.diff:

    mov ax,1

.done:

    pop di
    pop si
    ret


; ----------------------------------------------------------
; CFS_NameCompare
;
; Compare:
;
;   "System"
;   "boot.ini"
;
; against a directory entry.
;
; Input:
;   DS:SI -> Filename
;   ES:DI -> Directory entry
;
; Returns:
;   AX = 0 Equal
;   AX = 1 Different
; ----------------------------------------------------------

CFS_NameCompare:

    push si
    push di
    push bx

    mov bx,di

;==========================================================
; Compare filename
;==========================================================

.name:

    mov al,[si]

    cmp al,'.'
    je .extension

    test al,al
    jz .endName

    cmp al,[es:di]
    jne .fail

    inc si
    inc di
    jmp .name

.endName:

    cmp byte [es:di],0
    jne .fail

    mov di,bx
    add di,CFS_ENTRY_EXTENSION

    cmp byte [es:di],0
    jne .fail

    xor ax,ax
    jmp .done

;==========================================================
; Compare extension
;==========================================================

.extension:

    inc si

    mov di,bx
    add di,CFS_ENTRY_EXTENSION

.extLoop:

    mov al,[si]

    test al,al
    jz .endExt

    cmp al,[es:di]
    jne .fail

    inc si
    inc di
    jmp .extLoop

.endExt:

    cmp byte [es:di],0
    jne .fail

    xor ax,ax
    jmp .done

.fail:

    mov ax,1

.done:

    pop bx
    pop di
    pop si
    ret