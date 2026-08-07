MEMORY
{
    /* Bootloader occupies the first 4 KB of flash. */
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 4K

    /* 6 KB SRAM. Stack grows downward from the end.
       The first 64 bytes (0x20000000 - 0x2000003F) are the
       crash-dump region - .data/.bss/stack start after it. */
    RAM   (rwx) : ORIGIN = 0x20000040, LENGTH = 6K - 64
}

/* The Cortex-M0+ loads the stack pointer from vector-table entry 0.
   Starts at the end of RAM. */
_estack = ORIGIN(RAM) + LENGTH(RAM);

/*
 * Firmware region layout.
 *
 * The bootloader occupies the first 4 KB of flash (0x08000000 -
 * 0x08000FFF). The firmware image starts at the next page boundary,
 * which is 0x08001000, and extends to the end of flash. A small
 * metadata footer (fw_footer_t, 64 bytes) sits at the very end of
 * the firmware region; the bootloader reads it from there.
 *
 *   Region             Address                     Size
 *   ------------------------------------------------------------
 *   Bootloader         0x08000000 - 0x08000FFF     4 KB
 *   Firmware image     0x08001000 - 0x08007FBF     ~28 KB - 64 B
 *   Firmware footer    0x08007FC0 - 0x08007FFF     64 B
 */
FW_BASE = ORIGIN(FLASH) + 4K;         /* start of firmware region   */
FW_SIZE = 32K - 4K;                   /* remaining flash for FW     */

SECTIONS
{
    /* Vector table: must appear at the bootloader flash base. */
    .vectors :
    {
        . = ALIGN(4);
        KEEP(*(.vectors))
        . = ALIGN(4);
    } > FLASH

    ASSERT(ADDR(.vectors) == ORIGIN(FLASH),
           "bootloader vector table must start at FLASH origin")
    ASSERT((ADDR(.vectors) % 128) == 0,
           "bootloader vector table must be 128-byte aligned")
    ASSERT(SIZEOF(.vectors) == 192,
           "bootloader vector table must contain 48 words")

    /* Code and read-only data. LMA == VMA: execute in place from flash. */
    .text :
    {
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Initialised data. VMA in RAM, LMA in flash.
       runtime_init() copies it at boot. */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    ASSERT(LOADADDR(.data) + SIZEOF(.data) <= ORIGIN(FLASH) + LENGTH(FLASH),
           "bootloader image exceeds its 4 KB flash partition")

    /* Flash address where the initialized-data image is stored. */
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

    /* Remove metadata that isn't needed on the target. */
    /DISCARD/ :
    {
        *(.comment)
        *(.ARM.attributes)
        *(.note.*)
    }
}
