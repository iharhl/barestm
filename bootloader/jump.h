#ifndef JUMP_H
#define JUMP_H

#include "compiler.h"
#include "verify.h"

/*
 * Transfer execution from the bootloader to the validated firmware image.
 * Never returns.
 *
 * Firmware startup must re-enable interrupts after runtime initialisation
 * is complete.
 *
 * Called with a handoff produced by fw_verify().
 */
void fw_jump(const fw_handoff_t *handoff) ATTR_NORETURN;

#endif /* JUMP_H */
