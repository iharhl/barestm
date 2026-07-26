#ifndef FW_JUMP_H
#define FW_JUMP_H

/*
 * Transfer execution from the bootloader to the validated firmware image.
 *
 * This function never returns. It:
 *   1. Cleans up system exceptions and NVIC interrupts.
 *   2. Remaps the vector table to the firmware's table.
 *   3. Loads the firmware's stack pointer.
 *   4. Branches to the firmware's reset handler.
 *
 * Must only be called after fw_verify() returns 1.
 */

void fw_jump(void) __attribute__((noreturn));

#endif
