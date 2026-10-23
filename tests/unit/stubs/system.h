#ifndef SYSTEM_H
#define SYSTEM_H

#include "compiler.h"

/*
 * Host stub for core/system.h. Definitions live in helpers/halt_trap.h.
 */

void system_halt(void) ATTR_NORETURN;
void system_reset(void) ATTR_NORETURN;
void system_panic(void) ATTR_NORETURN;

#endif /* SYSTEM_H */
