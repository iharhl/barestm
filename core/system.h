#ifndef SYSTEM_H
#define SYSTEM_H

#include "compiler.h"
#include "interrupts.h"

/**
 * @file
 * @brief Halt, reset and panic.
 *
 * Three ways to stop:
 *   system_halt()  - deliberate stop: no crash record, no reset.
 *   system_reset() - deliberate reset.
 *   system_panic() - a bug was detected: record a crash, then halt.
 */

/**
 * @brief Mask IRQs and WFI forever.
 *
 * @todo
 * ARMv6-M cannot read DHCSR from the CPU (DAP-only), and bkpt without
 * a debugger hard faults. Check CPU arch and add bkpt in the future.
 */
void system_halt(void) ATTR_NORETURN ATTR_NOINLINE;

/** @brief Request a system reset. */
void system_reset(void) ATTR_NORETURN ATTR_NOINLINE;

/**
 * @brief Report a detected bug.
 *
 * Captures a crash record with fault type CRASH_FAULT_PANIC, the caller's
 * return address in aux, and r4-r11/MSP/PSP from inside the call, then halts.
 *
 * Callers with their own fault type or aux (e.g. a task) use
 * crash_dump_capture() instead.
 */
void system_panic(void) ATTR_NORETURN ATTR_NOINLINE;

#endif /* SYSTEM_H */
