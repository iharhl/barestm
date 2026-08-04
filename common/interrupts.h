#ifndef INTERRUPTS_H
#define INTERRUPTS_H

/*
 * Mask and unmask configurable interrupts through PRIMASK.
 * NMI and HardFault are not affected by these operations.
 */
 
static inline __attribute__((always_inline))
void interrupts_disable(void)
{
    __asm__ volatile("cpsid i" ::: "memory");
}

static inline __attribute__((always_inline))
void interrupts_enable(void)
{
    __asm__ volatile("cpsie i" ::: "memory");
}

#endif /* INTERRUPTS_H */
