#include "system.h"

#include "cpu.h"
#include "crash_dump.h"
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

void system_panic(void)
{
    /* Clear the Thumb bit so aux is the address to look up in the map. */
    const uintptr_t caller = (uintptr_t)__builtin_return_address(0) & ~1U;

    crash_dump_save(0, 0U, CRASH_FAULT_PANIC, (uint32_t)caller);
}
