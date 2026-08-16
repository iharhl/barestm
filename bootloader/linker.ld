MEMORY
{
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 4K
    RAM   (rwx): ORIGIN = 0x20000040, LENGTH = 6K - 64
}

INCLUDE sections.ld
INCLUDE ivt.ld
