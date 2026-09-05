MEMORY
{
    /* Bootloader region at the start of flash. */
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 4K

    /* 6 KB SRAM. The first 128 bytes are the crash-dump region. */
    RAM   (rwx): ORIGIN = 0x20000080, LENGTH = 6K - 128
}

INCLUDE sections.ld
INCLUDE ivt.ld
