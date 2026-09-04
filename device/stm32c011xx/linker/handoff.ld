MEMORY
{
    /* Firmware region after the 4 KB bootloader. The last 64 bytes
       are reserved for the metadata footer, so the code is limited
       to 28 KB - 64 bytes. */
    FLASH (rx) : ORIGIN = 0x08001000, LENGTH = 28K - 64

    /* 6 KB SRAM. The first 128 bytes are the crash-dump region. */
    RAM   (rwx): ORIGIN = 0x20000080, LENGTH = 6K - 128
}

INCLUDE sections.ld
INCLUDE ivt.ld
