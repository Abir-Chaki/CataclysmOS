SECTION .text.entry
BITS 16

global start
jmp start

%include "console.asm"
%include "pmode.asm"
%include "memmap.asm"

BITS 16

start:
    cli
    ;hlt
    ; Align DS and ES with CS (0x1000)
    mov ax, cs
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov si, MsgStart
    call puts
    call newline

    call DetectMemory

    call EnterProtectedMode

.hang:
    cli
    hlt
    jmp .hang

MsgStart db "Starting CataclysmOS...",0