#ifndef FW_JUMP_H
#define FW_JUMP_H

#include "compiler.h"
#include "fw_verify.h"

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

#endif /* FW_JUMP_H */
