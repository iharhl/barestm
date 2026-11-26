#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

/*
 * Host stub for interrupts.h.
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

static inline void irq_restore_sync(uint32_t primask)
{
    (void)primask;
}

static inline void nvic_enable_irq(uint32_t irqn)
{
    (void)irqn;
}

static inline void nvic_clear_pending_irq(uint32_t irqn)
{
    (void)irqn;
}

static inline void nvic_disable_irq(uint32_t irqn)
{
    (void)irqn;
}

#endif /* INTERRUPTS_H */
