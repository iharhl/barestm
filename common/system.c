#include "system.h"

void system_halt(void)
{
    interrupts_disable();

    if (DHCSR & DHCSR_C_DEBUGEN) {
        __asm__ volatile("bkpt #0");
    }

    for (;;) {
        __asm__ volatile("wfi");
    }
}
