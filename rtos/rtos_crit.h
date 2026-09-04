#ifndef RTOS_CRIT_H
#define RTOS_CRIT_H

/*
 * Nest-safe kernel lock.
 *
 * Enter/exit are thin wrappers around irq_save/irq_restore
 * so the kernel keeps its own lock API. rtos_crit_exit_sync is the only
 * kernel-specific extra - it restores PRIMASK with an ISB so a pended
 * PendSV runs before the caller reads switch-dependent state (sem
 * wait_result).
 *
 * Do not delay, yield, or wait on a semaphore while holding this lock:
 * those paths must take PendSV, and restoring a masked PRIMASK would
 * return before the switch. Nested rtos_crit_enter around a free mutex
 * lock or a try-once sem_take is fine.
 */

#include <stdint.h>

#include "interrupts.h"

__attribute__((always_inline)) static inline uint32_t rtos_crit_enter(void)
{
    return irq_save();
}

__attribute__((always_inline)) static inline void rtos_crit_exit(
    uint32_t primask)
{
    irq_restore(primask);
}

/*
 * Restore PRIMASK and flush the pipeline so a pended PendSV is taken
 * before the caller reads switch-dependent state (sem wait_result).
 */
__attribute__((always_inline)) static inline void rtos_crit_exit_sync(
    uint32_t primask)
{
    __asm__ volatile("msr primask, %0\n"
                     "isb"
                     :
                     : "r"(primask)
                     : "memory");
}

#endif /* RTOS_CRIT_H */
