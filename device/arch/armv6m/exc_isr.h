#ifndef EXC_ISR_H
#define EXC_ISR_H

#include <stdint.h>

#include "compiler.h"

/**
 * @file
 * @brief Checked interrupt handlers.
 */

/**
 * @brief Checked interrupt handler: lets a driver decide in plain C whether an
 * interrupt is recoverable or a crash.
 *
 * ```c
 * uint32_t my_irq_service(void);   // external linkage required
 * EXC_CHECKED_ISR(isr_xxx, my_irq_service)
 * ```
 *
 * The service runs as an ordinary C function on the interrupted stack.
 * It returns 0 to resume the interrupted code, or a nonzero reason to
 * record a crash. The record's fault_type is the handler's exception number
 * (CRASH_FAULT_IRQ_BASE + IRQn) and aux is the reason. It also holds the
 * interrupted code's stacked frame, r4-r11, MSP and PSP, exactly as a
 * HardFault capture would.
 *
 * This shim only loads the service address and branches to
 * exc_checked_entry (exc_entry.S). It uses only r0 and r2, which the
 * hardware has already stacked, and leaves lr (EXC_RETURN) and sp alone.
 *
 * The service is marked used so LTO keeps it.
 *
 * Use without a trailing semicolon: it expands to a function definition.
 */
/* clang-format off */
#define EXC_CHECKED_ISR(name, service)                                      \
    uint32_t service(void) ATTR_USED;                                       \
    ATTR_NAKED void name(void)                                              \
    {                                                                       \
        __asm__ volatile("ldr r2, =" #service "      \n"                    \
                         "ldr r0, =exc_checked_entry \n"                    \
                         "bx  r0                     \n");                  \
    }
/* clang-format on */

#endif /* EXC_ISR_H */
