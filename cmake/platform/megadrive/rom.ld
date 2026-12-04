/*
 * Memory map of a Mega Drive cartridge: the ROM from address 0 (vectors,
 * header, code, read-only data, the initial values of .data), the 64 KB of
 * work RAM at 0xFF0000 (.data copied there by crt0.s, .bss cleared there).
 */
OUTPUT_ARCH(m68k)
ENTRY(_start)

MEMORY
{
    rom (rx)  : ORIGIN = 0x000000, LENGTH = 4M
    ram (rwx) : ORIGIN = 0xFF0000, LENGTH = 64K
}

SECTIONS
{
    .text : {
        KEEP(*(.vectors))
        *(.text .text.*)
        *(.rodata .rodata.*)
        . = ALIGN(2);
    } > rom

    .data : {
        _data_start = .;
        *(.data .data.*)
        . = ALIGN(2);
        _data_end = .;
    } > ram AT > rom
    _data_load = LOADADDR(.data);

    .bss (NOLOAD) : {
        _bss_start = .;
        *(.bss .bss.* COMMON)
        . = ALIGN(2);
        _bss_end = .;
    } > ram

    _rom_end = LOADADDR(.data) + SIZEOF(.data);

    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
