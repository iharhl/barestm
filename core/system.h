#ifndef SYSTEM_H
#define SYSTEM_H

#include "interrupts.h"

/*
 * Mask IRQs and wfi forever.
 *
 * ARMv6-M cannot read DHCSR from the CPU (DAP-only), and bkpt without
 * a debugger hard faults. Check CPU arch and add bkpt in the future.
 */
void system_halt(void) __attribute__((__noreturn__, noinline));

/* Request a system reset. */
void system_reset(void) __attribute__((__noreturn__, noinline));

void system_reset(void) __attribute__((noreturn, noinline));

#endif /* SYSTEM_H */
