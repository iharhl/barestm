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

/*
 * isr_reset brings USART1 up before the C runtime when something needs it that
 * early: fault-time crash dumps (any startup consumer, including a fault during
 * runtime_init), bootloader debug logs, or the bootloader's UART update path.
 */
#if (defined(CRASH_DUMP_UART_ENABLE) && CRASH_DUMP_UART_ENABLE) ||           \
    (defined(BOOTLOADER_DEBUG_LOG_ENABLE) && BOOTLOADER_DEBUG_LOG_ENABLE) || \
    (defined(BOOTLOADER_IAP_ENABLE) && BOOTLOADER_IAP_ENABLE)
#define STARTUP_USART_EARLY_INIT 1
#else
#define STARTUP_USART_EARLY_INIT 0
#endif

/* Initialise the C data and zero-initialized data regions after reset. */
void runtime_init(void);

#endif /* STARTUP_H */
