/*
 * Shared Cortex-M startup: C runtime, isr_reset, and core exception aliases.
 *
 * Images link this object via barestm::startup (or the firmware layout
 * targets) and only need to define main() plus any IRQ handlers they
 * want to override. The device vector table lives in the selected
 * device pack (device/<part>/vectors.c).
 */

#include "startup.h"
#include "crash_dump.h"
#include "system.h"

#ifdef STARTUP_USART_EARLY_INIT
#include "usart.h"
#endif

extern int main(void);
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sidata;
extern uint32_t _sbss;
extern uint32_t _ebss;

ATTR_WEAK void isr_default(void)
{
    system_halt();
}

/* Core exceptions. NMI and HardFault are weak crash dump handlers
   in crash_dump_entry.c */
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_svcall(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_pendsv(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_systick(void);

/*
 * Set up the C runtime's memory after reset before main() runs:
 *   - .data: copy the initial values from flash (_sidata) into RAM
 *     (_sdata.._edata). Globals with initializers depend on this.
 *   - .bss: zero the uninitialized globals (_sbss.._ebss).
 */
static void runtime_init(void)
{
    const uint32_t *src = &_sidata;
    uint32_t *dst       = &_sdata;

    while (dst != &_edata) {
        *dst++ = *src++;
    }

    dst = &_sbss;
    while (dst != &_ebss) {
        *dst++ = 0U;
    }
}

void isr_reset(void)
{
    irq_disable();
    /* Uses only the reserved dump region, so it runs before the C runtime. */
    crash_dump_record_reset_cause();

#ifdef STARTUP_USART_EARLY_INIT
    (void)usart_console_init(STARTUP_USART_BRR);
#endif

    runtime_init();
    irq_enable();

    main();
    system_halt();
}
