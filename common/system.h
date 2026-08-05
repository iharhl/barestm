#ifndef SYSTEM_H
#define SYSTEM_H

#include "interrupts.h"
#include "stm32c011xx.h"

/*
 * Halts system execution permanently.
 *
 * Masks configurable interrupts, then:
 *   - If a debugger has enabled halting debug, it hits breakpoint
 *     so an attached probe can inspect state.
 *   - Otherwise (or after the debugger resumes) stays in `wfi`.
 */
static inline __attribute__((noreturn)) void system_halt(void)
{
    interrupts_disable();

    if (DHCSR & DHCSR_C_DEBUGEN) {
        __asm__ volatile("bkpt #0");
    }

    for (;;) {
        __asm__ volatile("wfi");
    }
}

#endif /* SYSTEM_H */
