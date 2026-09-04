ENTRY(start)
OUTPUT_FORMAT("binary")

SECTIONS
{
    . = 0x0000;

    .text : ALIGN(4)
    {
        *(.text.entry)   /* entry.asm must sit at offset 0 */
        *(.text*)
        *(.rodata*)
    }

    .data : ALIGN(4)
    {
        *(.data*)
    }

    .bss : ALIGN(4)
    {
        *(COMMON)
        *(.bss*)
    }
}