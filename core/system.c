#include "system.h"

#include "device.h"

void system_halt(void)
{
    irq_disable();

    for (;;) {
        __asm__ volatile("wfi");
    }
}

void system_reset(void)
{
    irq_disable();
    SCB_AIRCR = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;
    for (;;) {
        __asm__ volatile("wfi");
    }
}
