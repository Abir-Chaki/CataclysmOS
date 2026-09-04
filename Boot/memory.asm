SectorBuffer        equ 0x9000
DirectoryBuffer     equ 0x9200
FileBuffer          equ 0x9400
KernelNameBuffer    equ 0x9800

; Segment 0x1000 * 16 + Offset 0x0000 = Physical Address 0x10000
KernelSegment       equ 0x1000
KernelOffset        equ 0x0000