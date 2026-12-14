; ==========================================================
; CataclysmOS - BIOS memory map (INT 15h, AX=E820h)
;
; Must run in real mode, because only the BIOS knows which parts of the
; address space are real RAM. Results are left at fixed physical addresses
; for the kernel to read later:
;
;   0x0500           dword   number of entries stored
;   0x0504 + 24*n    entry n: base (8 bytes), length (8 bytes), type (4), flags (4)
;
; Entry types: 1 = usable RAM, 2 = reserved, 3 = ACPI reclaimable,
;              4 = ACPI NVS, 5 = bad memory.
; ==========================================================

[BITS 16]

MEMMAP_COUNT_ADDR   equ 0x0500
MEMMAP_ENTRIES_ADDR equ 0x0504
MEMMAP_MAX_ENTRIES  equ 64
E820_ENTRY_SIZE     equ 24
E820_SIGNATURE      equ 0x534D4150      ; "SMAP"

DetectMemory:
    pushad
    push es

    xor ax, ax
    mov es, ax                          ; ES = 0, so ES:DI addresses physical memory directly

    mov dword [es:MEMMAP_COUNT_ADDR], 0
    mov di, MEMMAP_ENTRIES_ADDR
    xor ebx, ebx                        ; BIOS continuation value; 0 = start of list
    xor bp, bp                          ; entries stored so far

.next:
    mov dword [es:di + 20], 1           ; older BIOSes return only 20 bytes; make the last field read "valid"
    mov eax, 0xE820
    mov edx, E820_SIGNATURE
    mov ecx, E820_ENTRY_SIZE
    int 0x15
    jc .finish                          ; carry set: not supported, or we ran off the end of the list

    mov edx, E820_SIGNATURE
    cmp eax, edx                        ; BIOS must echo "SMAP" back
    jne .finish

    mov eax, [es:di + 8]                ; length, low dword
    or  eax, [es:di + 12]               ; length, high dword
    jz  .skip                           ; ignore zero-length entries

    inc bp
    add di, E820_ENTRY_SIZE
    cmp bp, MEMMAP_MAX_ENTRIES
    jae .finish

.skip:
    test ebx, ebx                       ; ebx == 0 means that was the last entry
    jnz .next

.finish:
    movzx eax, bp
    mov [es:MEMMAP_COUNT_ADDR], eax

    pop es
    popad
    ret
