/* Example: bring-your-own MEMORY map for barestm::startup.
 *
 * Change ORIGIN/LENGTH to match your partition. The boot-data region at the SRAM
 * base is carved from RAM. Shared section layout (isr_vector, .text, .data, .bss,
 * .noinit, .heap, _estack) comes from core/linker/sections.ld via INCLUDE.
 * Device IVT size/alignment asserts come from device/<part>/linker/ivt.ld.
 */
MEMORY
{
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 32K
    RAM   (rwx): ORIGIN = 0x20000080, LENGTH = 6K - 128
}

INCLUDE sections.ld
INCLUDE ivt.ld
