#include "system.h"

#include "cpu.h"
#include "device.h"

void system_halt(void)
{
    irq_disable();

    for (;;) {
        cpu_wfi();
    }
}

void system_reset(void)
{
    irq_disable();

    cpu_dsb();
    SCB_AIRCR = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;
    cpu_dsb();

    for (;;) {
        cpu_wfi();
    }
}
