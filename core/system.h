#ifndef SYSTEM_H
#define SYSTEM_H

#include "device.h"
#include "interrupts.h"

/*
 * Mask IRQs, bkpt if a debugger is attached, then wfi forever.
 */
void system_halt(void) __attribute__((noreturn));

#endif /* SYSTEM_H */
