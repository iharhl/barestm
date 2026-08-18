/*
 * Example: barestm::startup with a consumer-owned linker script.
 *
 * The package supplies the vector table, isr_reset, C runtime, and crash
 * dump. FLASH/RAM layout comes from this directory's linker.ld (passed to
 * barestm_target_image), not from barestm::firmware{,_direct}.
 */

#include "system.h"

int main(void)
{
    system_halt();
}
