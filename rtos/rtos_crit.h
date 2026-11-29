#ifndef RTOS_CRIT_H
#define RTOS_CRIT_H

/*
 * Nest-safe kernel lock.
 *
 * Thin wrappers around irq_save/irq_restore/irq_restore_sync so the kernel
 * keeps its own lock API. rtos_crit_exit_sync restores PRIMASK with an ISB
 * so a pended PendSV runs before the blocking call returns (delay, yield,
 * sem take, event wait, queue send or receive).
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

/*
 * Restore PRIMASK and flush the pipeline so a pended PendSV is taken
 * before the next instruction. Ends every blocking call.
 */
static ATTR_INLINE void rtos_crit_exit_sync(uint32_t primask)
{
    irq_restore_sync(primask);
}

#endif /* RTOS_CRIT_H */
