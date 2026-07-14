; ==========================================================
; Cataclysm Boot Manager
; Disk Library
; ==========================================================

BootDrive db 0

DAP:
.size       db 16
.reserved   db 0
.count      dw 0
.offset     dw 0
.segment    dw 0
.lba        dq 0

; ----------------------------------------------------------
; DiskReadLBA
;
; AX  = sector count
; BX  = destination offset
; ES  = destination segment
; EDX = starting LBA
;
; Returns
;   CF clear = success
;   CF set   = failure
; ----------------------------------------------------------

DiskReadLBA:

    push ax
    push bx
    push dx
    push si

    mov [DAP.count], ax
    mov [DAP.offset], bx
    mov [DAP.segment], es

    mov dword [DAP.lba], edx
    mov dword [DAP.lba+4], 0

    mov si, DAP

    mov ah,42h
    mov dl,[BootDrive]

    int 13h

    pop si
    pop dx
    pop bx
    pop ax

    ret