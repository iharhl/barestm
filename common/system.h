#ifndef SYSTEM_H
#define SYSTEM_H

#include "interrupts.h"
#include "stm32c011xx.h"

/*
 * Mask IRQs, bkpt if a debugger is attached, then wfi forever.
 */
void system_halt(void) __attribute__((noreturn));

#endif /* SYSTEM_H */
