[BITS 16]
ORG 0x8000

STAGE2_SECTORS equ 4

start:
    jmp main
    cli
    hlt

%include "console.asm"      ; putc, puts
%include "memory.asm"       ; memory layout
%include "strings.asm"      ; strcmp, strlen
%include "disk.asm"         ; disk routines
%include "cfs.asm"          ; CFS driver
%include "boot.asm"         ; Boot Configs and Kernel LDR

main:

    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    sti

    mov [BootDrive], dl

    call clear_screen
    call newline

    mov si, Banner
    call puts
    call newline

    ;----------------------------------------------------------
    ; Mount filesystem
    ;----------------------------------------------------------

    call CFS_Mount
    jc DiskError

    ;----------------------------------------------------------
    ; Read root directory
    ;----------------------------------------------------------

    mov si, MsgRead
    call puts

    call CFS_LoadCurrentDirectory
    jc DiskError

    mov si, MsgOK
    call puts

    ;----------------------------------------------------------
    ; Locate A:\System
    ;----------------------------------------------------------

    mov si, MsgSystem
    call puts

    mov si, SystemName
    call CFS_FindEntry
    jc SystemError

    mov si, MsgOK
    call puts


    ;----------------------------------------------------------
    ; Enter A:\System
    ;----------------------------------------------------------

    mov si, MsgCD
    call puts

    call CFS_ChangeDirectory
    jc SystemError

    mov si, MsgOK
    call puts

    ;----------------------------------------------------------
    ; Locate and load boot.ini
    ;----------------------------------------------------------

    mov si, MsgLocateBootINI
    call puts

    mov si, BootININame

    xor ax, ax
    mov es, ax
    mov bx, FileBuffer

    call CFS_LoadFile
    jc BootINIError

    mov si, MsgOK
    call puts


    ;----------------------------------------------------------
    ; Parse boot.ini
    ;----------------------------------------------------------

    mov si, MsgParseBootINI
    call puts

    call ParseBootINI
    jc InvalidBootINI

    mov si, MsgOK
    call puts

    ;----------------------------------------------------------
    ; Locate kernel
    ;----------------------------------------------------------

    mov si, MsgLocateKernel
    call puts
    mov si, KernelNameBuffer
    call puts
    mov si, MsgDots
    call puts

    mov si, KernelNameBuffer
    call CFS_FindEntry
    jc KernelMissing

    mov si, MsgOK
    call puts

    ;----------------------------------------------------------
    ; Load kernel
    ;----------------------------------------------------------

    mov si, MsgLoadKernel
    call puts

    mov si, KernelNameBuffer
    call puts

    mov si, MsgDots
    call puts

    xor ax, ax
    mov ax, KernelSegment
    mov es, ax
    mov bx, KernelOffset

    mov si, KernelNameBuffer
    call CFS_LoadFile
    jc KernelCorrupted

    mov si, MsgOK
    call puts

    jmp KernelSegment:KernelOffset

.hang:
    cli
    hlt
    jmp .hang

;==========================================================
; Error handlers
;==========================================================

DiskError:

    mov si, MsgFail
    call puts
    call newline

    mov si, DiskErrorMsg
    call puts
    jmp main.hang

SystemError:

    mov si, MsgFail
    call puts
    call newline

    mov si, SystemErrorMsg
    call puts
    jmp main.hang

BootINIError:

    mov si, MsgFail
    call puts
    call newline

    mov si, BootINIErrorMsg
    call puts
    jmp main.hang

InvalidBootINI:

    mov si, MsgFail
    call puts
    call newline

    mov si, InvalidBootINIErrorMsg
    call puts

    jmp main.hang

KernelMissing:

    mov si, MsgFail
    call puts
    call newline

    mov si, KernelNameBuffer
    call puts
    mov si, KernelMissingErrorMsg
    call puts

    jmp main.hang

KernelCorrupted:

    mov si, MsgFail
    call puts
    call newline

    mov si, KernelNameBuffer
    call puts
    mov si, KernelCorruptErrorMsg
    call puts

    jmp main.hang

;==========================================================
; Strings
;==========================================================

DiskErrorMsg      db "Disk Read Failed!",0
SystemErrorMsg    db "Missing 'System' Folder",0
BootINIErrorMsg   db "Boot.ini is missing",0
InvalidBootINIErrorMsg db "Boot.ini is invalid",0
KernelMissingErrorMsg db " is missing",0
KernelCorruptErrorMsg db " is corrupted",0

Banner            db "=============== Cataclysm Boot Manager V1.0 ================",0

SystemName        db "System",0
BootININame       db "boot.ini",0

times (STAGE2_SECTORS * 512)-($-$$) db 0