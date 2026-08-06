#ifndef STARTUP_H
#define STARTUP_H

#include <stdint.h>

/*
 * A Cortex-M vector entry is one 32-bit word. The first entry contains an
 * address-sized stack pointer; the remaining entries contain handler
 * addresses. Keeping both representations in one union makes that ABI
 * explicit without treating the stack pointer as a function pointer.
 */
typedef union {
    uint32_t stack_pointer;
    void (*handler)(void);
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

/* Initialise the C data and zero-initialised data regions after reset. */
void runtime_init(void);

#endif /* STARTUP_H */
