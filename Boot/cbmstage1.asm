; ===========================================
; Cataclysm Boot Manager
; Stage 1 (LBA)
; ===========================================

[BITS 16]
[ORG 0x7C00]

STAGE2_SEGMENT equ 0x0000
STAGE2_OFFSET  equ 0x8000
STAGE2_LBA     equ 1
STAGE2_SECTORS equ 4

start:
    cli

    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    sti

    mov [BootDrive], dl

    ;-----------------------------
    ; Check for LBA support
    ;-----------------------------

    mov ax, 0x4100
    mov bx, 0x55AA
    mov dl, [BootDrive]

    int 0x13

    jc NoLBA

    cmp bx, 0xAA55
    jne NoLBA

    test cx, 1
    jz NoLBA

    ; Print 'L'
    ;mov ah, 0x0E
    ;mov al, 'L'
    ;int 0x10

    ;-----------------------------
    ; Read Stage 2
    ;-----------------------------

    mov si, DAP

    mov ah, 0x42
    mov dl, [BootDrive]

    int 0x13

    jc ReadError

    ; Preserve dl just in case
    mov dl, [BootDrive]

    ; Jump to Stage 2
    jmp STAGE2_SEGMENT:STAGE2_OFFSET

;---------------------------------

NoLBA:

    mov si, MsgNoLBA
    jmp PrintString

ReadError:

    mov si, MsgReadError

PrintString:

.next:
    lodsb
    test al, al
    jz $

    mov ah,0x0E
    int 0x10

    jmp .next

;---------------------------------

BootDrive db 0

DAP:
    db 16
    db 0
    dw STAGE2_SECTORS
    dw STAGE2_OFFSET
    dw STAGE2_SEGMENT
    dq STAGE2_LBA

MsgNoLBA db "No LBA!",0
MsgReadError db "Read Error!",0

times 510-($-$$) db 0
dw 0xAA55