#ifndef RTOS_CRIT_H
#define RTOS_CRIT_H

/*
 * Nest-safe kernel lock.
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

/* Mask IRQs. Returns the previous PRIMASK for the matching exit. */
static ATTR_INLINE uint32_t rtos_crit_enter(void)
{
    return irq_save();
}

/* Restore the PRIMASK returned by rtos_crit_enter. */
static ATTR_INLINE void rtos_crit_exit(uint32_t primask)
{
    irq_restore(primask);
}

#endif /* RTOS_CRIT_H */
