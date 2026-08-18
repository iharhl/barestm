/*
 * Shared Cortex-M startup: C runtime, isr_reset, and core exception aliases.
 *
 * Images link this object via barestm::startup (or the firmware layout
 * targets) and only need to define main() plus any IRQ handlers they
 * want to override. The device vector table lives in the selected
 * device pack (device/<part>/vectors.c).
 *
 * isr_reset sequence:
 *   1. Mask configurable interrupts (safe after bootloader handoff).
 *   2. If STARTUP_USART_EARLY_INIT: usart_console_init() before C runtime
 *      (IAP, diag log, or UART crash dump).
 *   3. Copy .data and clear .bss.
 *   4. Unmask configurable interrupts.
 *   5. Call main(); halt if it returns.
 *
 * VTOR is owned by the entry path: hardware reset defaults to 0 (bootloader
 * or direct-reset image at 0x08000000); fw_jump() remaps it before handoff.
 */

#include "startup.h"
#include "system.h"

#if STARTUP_USART_EARLY_INIT
#include "usart.h"
#endif

extern int main(void);
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sidata;
extern uint32_t _sbss;
extern uint32_t _ebss;

void __attribute__((weak)) isr_default(void)
{
    system_halt();
}

/* Core exceptions. */
void __attribute__((weak, alias("isr_default"))) isr_nmi(void);
void __attribute__((weak, alias("isr_default"))) isr_hardfault(void);
void __attribute__((weak, alias("isr_default"))) isr_svcall(void);
void __attribute__((weak, alias("isr_default"))) isr_pendsv(void);
void __attribute__((weak, alias("isr_default"))) isr_systick(void);

void runtime_init(void)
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

#if STARTUP_USART_EARLY_INIT
    (void)usart_console_init(STARTUP_USART_BRR);
#endif

    runtime_init();
    irq_enable();

    main();
    system_halt();
}
