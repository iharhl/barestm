#ifndef RTOS_CRIT_H
#define RTOS_CRIT_H

/*
 * Nest-safe kernel lock: save PRIMASK, mask IRQs, restore on exit.
 * irq_enable() always unmasks; do not use it inside the kernel.
 * NMI and HardFault are not affected.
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

#endif /* RTOS_CRIT_H */
