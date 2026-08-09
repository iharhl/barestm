#ifndef STARTUP_H
#define STARTUP_H

#include <stdint.h>

/*
 * One 32-bit Cortex-M vector table word. Named members select the role:
 * stack_pointer (MSP at index 0), handler (exceptions/IRQs), or reserved
 * (unused device slots).
 */
typedef union {
    uint32_t stack_pointer;
    void (*handler)(void);
    uint32_t reserved;
} startup_vector_entry_t;

#define STM32C011_CORE_VECTOR_COUNT  16U
#define STM32C011_IRQ_COUNT          32U
#define STM32C011_VECTOR_COUNT       \
    (STM32C011_CORE_VECTOR_COUNT + STM32C011_IRQ_COUNT)
#define STM32C011_VECTOR_TABLE_SIZE  \
    (STM32C011_VECTOR_COUNT * sizeof(uint32_t))

/*
 * Image vector table placed in .vectors. Firmware and the bootloader both
 * link the shared startup object that defines this symbol.
 */
extern const startup_vector_entry_t __isr_vector[STM32C011_VECTOR_COUNT];

/* Initialise the C data and zero-initialized data regions after reset. */
void runtime_init(void);

#endif /* STARTUP_H */
