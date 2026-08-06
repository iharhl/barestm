MEMORY
{
    /* Direct-reset firmware owns the full 32 KB flash and replaces the
       bootloader. There is no packaging footer in this layout. */
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 32K

    /* 6 KB SRAM. The first 64 bytes (0x20000000 - 0x2000003F) are the
       crash-dump region and are never touched by startup: .data/.bss/stack
       start after it. */
    RAM   (rwx): ORIGIN = 0x20000040, LENGTH = 6K - 64
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* Vector table: must appear at flash base for hardware reset. */
    .vectors :
    {
        . = ALIGN(4);
        KEEP(*(.vectors))
        . = ALIGN(4);
    } > FLASH

    ASSERT(ADDR(.vectors) == ORIGIN(FLASH),
           "direct firmware vector table must start at FLASH origin")
    ASSERT((ADDR(.vectors) % 128) == 0,
           "direct firmware vector table must be 128-byte aligned")
    ASSERT(SIZEOF(.vectors) == 192,
           "direct firmware vector table must contain 48 words")

    .text :
    {
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Initialised data. runtime_init() copies it at boot. */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    _sidata = LOADADDR(.data);

    /* Zero-initialized data. runtime_init() clears this region. */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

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
