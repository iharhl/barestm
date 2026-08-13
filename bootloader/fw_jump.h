#ifndef FW_JUMP_H
#define FW_JUMP_H

#include "fw_verify.h"

/*
 * Transfer execution from the bootloader to the validated firmware image.
 *
 * This function never returns. It:
 *   1. Globally masks interrupts and cleans up system exceptions/NVIC state.
 *   2. Gates the CRC clock, and USART if the bootloader started it.
 *   3. Remaps the vector table to the firmware's table.
 *   4. Selects privileged Thread mode, loads MSP, and branches to the
 *      firmware's reset handler.
 *
 * Firmware startup must re-enable interrupts after runtime initialisation
 * is complete.
 *
 * Must only be called with a handoff produced by fw_verify().
 */

void fw_jump(const fw_handoff_t *handoff) __attribute__((noreturn));

#endif
