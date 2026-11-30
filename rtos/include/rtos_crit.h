#ifndef RTOS_CRIT_H
#define RTOS_CRIT_H

/**
 * @file
 * @brief Nest-safe kernel lock.
 *
 * Thin wrappers around irq_save/irq_restore so the kernel keeps its own lock
 * API.
 *
 * Do not delay, yield, or wait on a semaphore, event, or queue while holding
 * the lock.
 */

#include <stdint.h>

#include "cpu.h"
#include "interrupts.h"

/**
 * @brief Mask IRQs.
 *
 * @return The previous PRIMASK, for the matching rtos_crit_exit.
 */
static ATTR_INLINE uint32_t rtos_crit_enter(void)
{
    return irq_save();
}

/**
 * @brief Restore the PRIMASK returned by rtos_crit_enter.
 *
 * @param primask Value the matching rtos_crit_enter returned.
 */
static ATTR_INLINE void rtos_crit_exit(uint32_t primask)
{
    irq_restore(primask);
}

#endif /* RTOS_CRIT_H */
