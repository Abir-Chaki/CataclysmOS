; ==========================================================
; Cataclysm File System Driver
; ==========================================================

CFS_SUPERBLOCK_LBA equ 32
; ----------------------------------------------------------
; Directory Entry Layout
; ----------------------------------------------------------

CFS_ENTRY_NAME         equ 0
CFS_ENTRY_EXTENSION    equ 32
CFS_ENTRY_ATTRIBUTES   equ 40
CFS_ENTRY_FIRSTSECTOR  equ 44
CFS_ENTRY_SECTORCOUNT  equ 48
CFS_ENTRY_FILESIZE     equ 52
CFS_DIRECTORY_ENTRIES  equ 8

; ----------------------------------------------------------
; Attributes
; ----------------------------------------------------------

CFS_ATTR_FILE          equ 0x01
CFS_ATTR_DIRECTORY     equ 0x02
CFS_ATTR_SYSTEM        equ 0x04
CFS_ATTR_HIDDEN        equ 0x08

; ----------------------------------------------------------
; Globals
; ----------------------------------------------------------

CurrentDirectorySector dd 0
FirstFreeSector        dd 0

; ----------------------------------------------------------
; CFS_Mount
;
; Mounts the Cataclysm File System.
;
; Returns:
;   CF = 0 Success
;   CF = 1 Failure
; ----------------------------------------------------------

CFS_Mount:

    push ax
    push bx
    push dx
    push si
    push es

    mov si, MsgMount
    call puts

    xor ax, ax
    mov es, ax

    mov ax, 1
    mov bx, SectorBuffer
    mov dx, CFS_SUPERBLOCK_LBA

    call DiskReadLBA
    jc .fail

    ; Check "CFS1"

    cmp byte [SectorBuffer+0], 'C'
    jne .fail

    cmp byte [SectorBuffer+1], 'F'
    jne .fail

    cmp byte [SectorBuffer+2], 'S'
    jne .fail

    cmp byte [SectorBuffer+3], '1'
    jne .fail

    ; Cache values from superblock

    mov eax, [SectorBuffer+12]
    mov [CurrentDirectorySector], eax

    mov eax, [SectorBuffer+16]
    mov [FirstFreeSector], eax

    mov si, MsgOK
    call puts

    clc
    jmp .done

.fail:

    mov si, MsgFail
    call puts

    stc

.done:

    pop es
    pop si
    pop dx
    pop bx
    pop ax
    ret

; ----------------------------------------------------------
; CFS_LoadCurrentDirectory
;
; Reads the current directory into DirectoryBuffer.
;
; Returns:
;   CF = 0 Success
;   CF = 1 Failure
; ----------------------------------------------------------

CFS_LoadCurrentDirectory:

    push ax
    push bx
    push dx
    push si
    push es

    xor ax, ax
    mov es, ax

    mov ax, 1
    mov bx, DirectoryBuffer

    mov edx, [CurrentDirectorySector]

    call DiskReadLBA
    jc .fail

    clc
    jmp .done

.fail:

    mov si, MsgFail
    call puts

    stc

.done:

    pop es
    pop si
    pop dx
    pop bx
    pop ax
    ret

CFS_ListDirectory:

    push ax
    push cx
    push si

    mov si,MsgList
    call puts

    mov si,DirectoryBuffer
    mov cx,8

.loop:

    cmp byte [si],0
    je .next

    call newline

    push si
    call puts
    pop si

.next:

    add si,64
    loop .loop

    call newline

    pop si
    pop cx
    pop ax
    ret

; ----------------------------------------------------------
; CFS_FindEntry
;
; Input:
;   DS:SI -> filename
;
; Output:
;   CF = 0  found
;        DI -> directory entry
;
;   CF = 1  not found
; ----------------------------------------------------------

CFS_FindEntry:

    push ax
    push bx
    push cx
    push dx
    push si
    push es

    mov bx,si              ; save filename pointer

    xor ax,ax
    mov es,ax

    mov di,DirectoryBuffer
    mov cx,CFS_DIRECTORY_ENTRIES

.next:

    ; Empty entry?
    cmp byte [es:di+CFS_ENTRY_NAME],0
    je .skip

    mov si,bx

    call CFS_NameCompare

    cmp ax,0
    je .found

.skip:

    add di,64
    loop .next

    stc
    jmp .done

.found:

    clc

.done:

    pop es
    pop si
    pop dx
    pop cx
    pop bx
    pop ax

    ret

; ----------------------------------------------------------
; CFS_ChangeDirectory
;
; Input:
;   DI -> Directory entry
;
; Output:
;   CF = 0 Success
;   CF = 1 Failure
; ----------------------------------------------------------

; ----------------------------------------------------------
; DI -> directory entry
; ----------------------------------------------------------

CFS_ChangeDirectory:

    push ax

    test byte [di + CFS_ENTRY_ATTRIBUTES], CFS_ATTR_DIRECTORY
    jz .attrFail

    mov eax, [di + CFS_ENTRY_FIRSTSECTOR]
    mov [CurrentDirectorySector], eax

    call CFS_LoadCurrentDirectory
    jc .readFail

    clc
    jmp .done

.attrFail:
    mov al,'A'
    call putc
    stc
    jmp .done

.readFail:
    mov al,'R'
    call putc
    stc


.fail:

    stc

.done:

    pop ax
    ret

; ----------------------------------------------------------
; DS:SI -> filename
; ES:BX -> destination
; ----------------------------------------------------------

CFS_LoadFile:

    push ax
    push dx
    push di

    call CFS_FindEntry
    jc .fail

    mov al,[di+CFS_ENTRY_FIRSTSECTOR]
    add al,'0'
    call putc

    mov al,' '
    call putc

    mov al,[di+CFS_ENTRY_SECTORCOUNT]
    add al,'0'
    call putc

    call newline

    test byte [di+CFS_ENTRY_ATTRIBUTES],CFS_ATTR_DIRECTORY
    jnz .fail

    mov ax,[di+CFS_ENTRY_SECTORCOUNT]
    mov edx,[di+CFS_ENTRY_FIRSTSECTOR]

    call DiskReadLBA
    jc .fail

    clc
    jmp .done

.fail:

    stc

.done:

    pop di
    pop dx
    pop ax

    ret
; ----------------------------------------------------------
; Messages
; ----------------------------------------------------------

MsgMount db "Mounting Root Directory as Drive A. . . ",0
MsgRead  db "Reading Drive A. . . ",0
MsgSystem db "Locating A:\System. . . ", 0
MsgCD db "Entering A:\System. . . ", 0
MsgLocateBootINI db "Locating A:\System\boot.ini. . . ",0
MsgParseBootINI db "Parsing A:\System\boot.ini. . . ",0

MsgOK    db "OK",13,10,0
MsgFail  db "FAILED",13,10,0

MsgList db "Contents:",13,10,0



    