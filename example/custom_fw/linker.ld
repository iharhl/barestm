/* Example: bring-your-own MEMORY map for stm32c011::startup.
 *
 * Change ORIGIN/LENGTH to match your partition. The shared section layout
 * (isr_vector, .text, .data, .bss, .noinit, crash-dump RAM reserve) comes from
 * common/linker/sections.ld via INCLUDE.
 */
MEMORY
{
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 32K
    RAM   (rwx): ORIGIN = 0x20000040, LENGTH = 6K - 64
}

INCLUDE sections.ld
