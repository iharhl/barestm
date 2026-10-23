#ifndef STARTUP_H
#define STARTUP_H

#include <stdint.h>

#include "device.h"

/*
 * One 32-bit Cortex-M vector table word. Named members select the role:
 * stack_pointer (MSP at index 0), handler (exceptions/IRQs), or reserved
 * (unused device slots).
 */
typedef union {
    uint32_t stack_pointer;
    void (*handler)(void);
    uint32_t reserved;
} ivt_entry_t;

/*
 * Image vector table placed in .isr_vector. Firmware and the bootloader both
 * link the shared startup object that defines this symbol.
 */
extern const ivt_entry_t __isr_vector[STM32_VECTOR_COUNT];

#endif /* STARTUP_H */
