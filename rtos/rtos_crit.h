#ifndef RTOS_CRIT_H
#define RTOS_CRIT_H

/*
 * Nest-safe kernel lock: save PRIMASK, mask IRQs, restore on exit.
 * irq_enable() always unmasks; do not use it inside the kernel.
 * NMI and HardFault are not affected.
 *
 * Do not delay, yield, or wait on a semaphore while holding this lock.
 * Those APIs must take PendSV; restoring a masked PRIMASK would return
 * before the switch. Nested rtos_crit_enter around a free mutex lock or
 * a try-once sem_take is fine.
 */

#include <stdint.h>

__attribute__((always_inline)) static inline uint32_t rtos_crit_enter(void)
{
    uint32_t primask;

    __asm__ volatile("mrs %0, primask" : "=r"(primask)::"memory");
    __asm__ volatile("cpsid i" ::: "memory");
    return primask;
}

__attribute__((always_inline)) static inline void rtos_crit_exit(
    uint32_t primask)
{
    __asm__ volatile("msr primask, %0" ::"r"(primask) : "memory");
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
