ENTRY(SystemStartup)
OUTPUT_FORMAT("binary")

SECTIONS
{
    . = 0x11000;

    .text : ALIGN(4)
    {
        *(.text.startup)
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
    _kernel_end = ALIGN(4096);
}