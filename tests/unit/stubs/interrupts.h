#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

/*
 * Host stub for core/interrupts.h.
 */

static inline void irq_disable(void) {}

static inline void irq_enable(void) {}

static inline uint32_t irq_save(void)
{
    return 0U;
}

static inline void irq_restore(uint32_t primask)
{
    (void)primask;
}

#endif /* INTERRUPTS_H */
