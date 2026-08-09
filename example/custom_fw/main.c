/*
 * Example: stm32c011::startup with a consumer-owned linker script.
 *
 * The package supplies the vector table, Reset_Handler, C runtime, and crash
 * dump. FLASH/RAM layout comes from this directory's linker.ld (passed to
 * add_flash_target), not from stm32c011::firmware{,_direct}.
 */

#include "system.h"

int main(void)
{
    system_halt();
}
