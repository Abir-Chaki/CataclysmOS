; ==========================================================
; CataclysmOS Protected Mode
; ==========================================================

[BITS 16]

CODE_SEG equ 0x08
DATA_SEG equ 0x10

EnableA20:
    in      al, 0x92
    or      al, 00000010b
    out     0x92, al
    ret

EnterProtectedMode:
    cli

    call EnableA20

    ; 1. Calculate physical linear address of GDTStart: (CS << 4) + GDTStart
    xor eax, eax
    mov ax, cs
    shl eax, 4
    add eax, GDTStart
    mov [GDTDescriptor + 2], eax    ; Fill GDTR base address

    ; 2. Calculate physical linear target address for 32-bit entry point
    xor eax, eax
    mov ax, cs
    shl eax, 4
    add eax, ProtectedModeEntry
    mov [FarJumpPtr], eax           ; Put 32-bit offset into memory pointer

    ; 3. Load GDT
    lgdt [GDTDescriptor]

    ; 4. Enable Protected Mode (CR0.PE = 1)
    mov eax, cr0
    or  eax, 1
    mov cr0, eax

    ; 5. Far jump using indirect pointer [FarJumpPtr]
    ; This cleanly switches CS to 0x08 and jumps to the 32-bit entry point
    jmp far dword [FarJumpPtr]


align 4
FarJumpPtr:
    dd 0                            ; 32-bit Offset (Calculated at runtime above)
    dw CODE_SEG                     ; 16-bit Selector (0x08)

align 8
GDTStart:
    dq 0                            ; Null Descriptor
    dq 0x00CF9A000000FFFF           ; 32-bit Code (0x08) - Base=0, Limit=4GB
    dq 0x00CF92000000FFFF           ; 32-bit Data (0x10) - Base=0, Limit=4GB
GDTEnd:

GDTDescriptor:
    dw GDTEnd - GDTStart - 1        ; Limit
    dd 0                            ; Dynamic linear base


[BITS 32]

; NOTE: this must match linker_pmode.ld's ". = 0x11000" origin, since
; entry.bin is padded to exactly 0x1000 (4096) bytes and pmode_kernel.bin
; is concatenated immediately after it, loaded at physical 0x10000.
ProtectedModeEntry:
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov esp, 0x200000

    mov eax, 0x11000
    call eax

.hang:
    cli
    hlt
    jmp .hang