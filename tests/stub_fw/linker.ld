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
    /* Vector table: must appear at the firmware flash base (0x08001000). */
    .vectors :
    {
        . = ALIGN(4);
        KEEP(*(.vectors))
        . = ALIGN(4);
    } > FLASH

    ASSERT(ADDR(.vectors) == ORIGIN(FLASH),
           "firmware vector table must start at FLASH origin")
    ASSERT((ADDR(.vectors) % 128) == 0,
           "firmware vector table must be 128-byte aligned")
    ASSERT(SIZEOF(.vectors) == 192,
           "firmware vector table must contain 48 words")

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
