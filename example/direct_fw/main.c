/*
 * Example: firmware with no bootloader.
 *
 * Links stm32c011::firmware_direct - vectors, Reset_Handler, C runtime init,
 * and a full-flash linker script at 0x08000000 come from the package. Flash
 * the resulting .bin/.hex at the start of flash and reset; there is no
 * handoff and no CRC footer.
 */

#include "system.h"

int main(void)
{
    system_halt();
}
