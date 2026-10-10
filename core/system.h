#ifndef SYSTEM_H
#define SYSTEM_H

#include "compiler.h"
#include "interrupts.h"

/*
 * Mask IRQs and wfi forever.
 *
 * TODO:
 * ARMv6-M cannot read DHCSR from the CPU (DAP-only), and bkpt without
 * a debugger hard faults. Check CPU arch and add bkpt in the future.
 */
void system_halt(void) NORETURN __attribute__((noinline));

/* Request a system reset. */
void system_reset(void) NORETURN __attribute__((noinline));

#endif /* SYSTEM_H */
