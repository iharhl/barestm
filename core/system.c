#include "system.h"

void system_halt(void)
{
    irq_disable();

    for (;;) {
        __asm__ volatile("wfi");
    }
}
