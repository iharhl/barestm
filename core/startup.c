/*
 * Shared Cortex-M startup: C runtime and isr_reset.
 *
 * Images link this object via barestm::startup (or the firmware layout
 * targets) and only need to define main() plus any IRQ handlers they
 * want to override. The vector table lives in the selected device pack
 * (device/<part>/vectors.c).
 */

#include "startup.h"
#include "bootdata.h"
#include "system.h"

extern int main(void);
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sidata;
extern uint32_t _sbss;
extern uint32_t _ebss;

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
    /* Uses only the boot-data region, so it runs before the C runtime. */
    bootdata_init();

    runtime_init();
    irq_enable();

    /* main() must not return. */
    main();
    system_panic();
}
