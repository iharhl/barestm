#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

/*
 * Use irq_save / irq_restore for critical sections: save disables interrupts,
 * and restore reinstates the previous state, so nested sections stay safe.
 *
 * Use irq_disable / irq_enable to set the state explicitly (e.g. at startup).
 * Pair them only when interrupts were enabled on entry; otherwise irq_enable
 * could re-enable interrupts inside an enclosing critical section.
 *
 * All four operate on PRIMASK and do not change individual IRQ enables or
 * priorities; NMI and HardFault are unaffected.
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
