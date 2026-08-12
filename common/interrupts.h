#ifndef INTERRUPTS_H
#define INTERRUPTS_H

/*
 * Mask and unmask configurable interrupts through PRIMASK.
 * NMI and HardFault are not affected by these operations.
 */

__attribute__((always_inline)) static inline void irq_disable(void)
{
    __asm__ volatile("cpsid i" ::: "memory");
}

__attribute__((always_inline)) static inline void irq_enable(void)
{
    __asm__ volatile("cpsie i" ::: "memory");
}

#endif /* INTERRUPTS_H */
