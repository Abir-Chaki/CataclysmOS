; ==========================================================
; Cataclysm Boot Manager
; Boot Configuration
; ==========================================================

; ----------------------------------------------------------
; ParseBootINI
;
; Expects:
;
; [boot]
; kernel=ckernel.cxe
;
; Returns:
;   CF = 0 Success
;   CF = 1 Invalid boot.ini
; ----------------------------------------------------------

ParseBootINI:

    push ax
    push si
    push di

    mov si, FileBuffer

;----------------------------------------------------------
; Verify "[boot]"
;----------------------------------------------------------

    cmp byte [si], '['
    jne .fail
    inc si

    cmp byte [si], 'b'
    jne .fail
    inc si

    cmp byte [si], 'o'
    jne .fail
    inc si

    cmp byte [si], 'o'
    jne .fail
    inc si

    cmp byte [si], 't'
    jne .fail
    inc si

    cmp byte [si], ']'
    jne .fail
    inc si

;----------------------------------------------------------
; Skip CR/LF after [boot]
;----------------------------------------------------------

.skipNewline:

    mov al,[si]

    cmp al,13
    je .skipOne

    cmp al,10
    je .skipOne

    jmp .checkKernel

.skipOne:

    inc si
    jmp .skipNewline

;----------------------------------------------------------
; Verify "kernel="
;----------------------------------------------------------

.checkKernel:

    cmp byte [si],'k'
    jne .fail
    inc si

    cmp byte [si],'e'
    jne .fail
    inc si

    cmp byte [si],'r'
    jne .fail
    inc si

    cmp byte [si],'n'
    jne .fail
    inc si

    cmp byte [si],'e'
    jne .fail
    inc si

    cmp byte [si],'l'
    jne .fail
    inc si

    cmp byte [si],'='
    jne .fail
    inc si

;----------------------------------------------------------
; Copy kernel filename
;----------------------------------------------------------

    mov di,KernelNameBuffer

.copy:

    mov al,[si]

    cmp al,0
    je .done

    cmp al,13
    je .done

    cmp al,10
    je .done

    mov [di],al

    inc si
    inc di

    jmp .copy

;----------------------------------------------------------
; Success
;----------------------------------------------------------

.done:

    mov byte [di],0

    clc

    pop di
    pop si
    pop ax
    ret

;----------------------------------------------------------
; Failure
;----------------------------------------------------------

.fail:

    stc

    pop di
    pop si
    pop ax
    ret