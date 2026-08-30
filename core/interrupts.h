#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

/*
 * Mask and unmask configurable interrupts through PRIMASK.
 * NMI and HardFault are not affected by these operations.
 *
 * Nested code must use irq_save / irq_restore.
 */

__attribute__((always_inline)) static inline void irq_disable(void)
{
    __asm__ volatile("cpsid i" ::: "memory");
}

__attribute__((always_inline)) static inline void irq_enable(void)
{
    __asm__ volatile("cpsie i" ::: "memory");
}

__attribute__((always_inline)) static inline uint32_t irq_save(void)
{
    uint32_t primask;

    __asm__ volatile("mrs %0, primask" : "=r"(primask)::"memory");
    __asm__ volatile("cpsid i" ::: "memory");
    return primask;
}

__attribute__((always_inline)) static inline void irq_restore(uint32_t primask)
{
    __asm__ volatile("msr primask, %0" ::"r"(primask) : "memory");
}

#endif /* INTERRUPTS_H */
