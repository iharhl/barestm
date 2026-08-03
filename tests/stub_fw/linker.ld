MEMORY
{
    /* Firmware region after the 4 KB bootloader. The last 64 bytes
       (0x08007FC0 - 0x08007FFF) are reserved for the metadata footer,
       so the code is limited to 28 KB - 64 bytes. */
    FLASH (rx) : ORIGIN = 0x08001000, LENGTH = 28K - 64

    /* 6 KB SRAM. The first 64 bytes (0x20000000 - 0x2000003F) are the
       crash-dump region and are never touched by startup: .data/.bss/stack
       start after it. */
    RAM   (rwx): ORIGIN = 0x20000040, LENGTH = 6K - 64
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .vectors :
    {
        . = ALIGN(4);
        KEEP(*(.vectors))
        . = ALIGN(4);
    } > FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    _sidata = LOADADDR(.data);

    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /* Startup code ignores this section: variables placed here keep their
       power-on contents, so a debugger can use them for validation. */
    .noinit (NOLOAD) :
    {
        . = ALIGN(4);
        _snoinit = .;
        *(.noinit*)
        . = ALIGN(4);
        _enoinit = .;
    } > RAM

    /DISCARD/ :
    {
        *(.comment)
        *(.ARM.attributes)
        *(.note.*)
    }
}
