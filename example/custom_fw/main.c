/*
 * Example: stm32::startup with a consumer-owned linker script.
 *
 * The package supplies the vector table, isr_reset, C runtime, and crash
 * dump. FLASH/RAM layout comes from this directory's linker.ld (passed to
 * stm32_target_image), not from stm32::firmware{,_direct}.
 */

#include "system.h"

int main(void)
{
    system_halt();
}
