#ifndef SYSTEM_H
#define SYSTEM_H

/*
 * Halts system execution permanently.
 *
 * In Debug builds it triggers a breakpoint to immediately pause execution
 * for an attached debugger.
 *
 * In Release builds (or if the debugger resumes), it enters a low-power
 * Wait For Interrupt loop, allowing a hardware watchdog to safely reset.
 */
static inline __attribute__((noreturn)) void system_halt(void)
{
#ifdef DEBUG
    __asm__ volatile("bkpt #0");
#endif

    for (;;) {
        __asm__ volatile("wfi");
    }
}

#endif /* SYSTEM_H */
