#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

#include "cpu.h"
#include "scs.h"

/*
 * Use irq_save / irq_restore for critical sections: save disables interrupts,
 * and restore reinstates the previous state, so nested sections stay safe.
 *
 * Use irq_disable / irq_enable to set the state explicitly (e.g. at startup).
 * Pair them only when interrupts were enabled on entry; otherwise irq_enable
 * could re-enable interrupts inside an enclosing critical section.
 *
 * Use nvic_enable_irq / nvic_disable_irq to gate one device IRQ line
 * (IRQ numbers come from the device pack).
 */

static ATTR_INLINE void irq_disable(void)
{
    __asm__ volatile("cpsid i" ::: "memory");
}

static ATTR_INLINE void irq_enable(void)
{
    __asm__ volatile("cpsie i" ::: "memory");
}

static ATTR_INLINE uint32_t irq_save(void)
{
    uint32_t primask = cpu_get_primask();

    irq_disable();
    return primask;
}

static ATTR_INLINE void irq_restore(uint32_t primask)
{
    cpu_set_primask(primask);
}

/*
 * Restore IRQs and call ISB. Interrupt that unmask restores is
 * taken immediately.
 */
static ATTR_INLINE void irq_restore_sync(uint32_t primask)
{
    cpu_set_primask(primask);
    cpu_isb();
}

/* Arm device IRQ so the NVIC can take it. */
static ATTR_INLINE void nvic_enable_irq(uint32_t irqn)
{
    NVIC_ISER[0] = (1U << irqn);
}

/* Drop a request the NVIC is holding for this device IRQ. */
static ATTR_INLINE void nvic_clear_pending_irq(uint32_t irqn)
{
    NVIC_ICPR[0] = (1U << irqn);
}

/* Stop the NVIC taking this device IRQ. */
static ATTR_INLINE void nvic_disable_irq(uint32_t irqn)
{
    NVIC_ICER[0] = (1U << irqn);
    /* DSB waits until the ICER write reaches the NVIC. ISB drops
     * already-fetched instructions that sampled the line as enabled,
     * so this IRQ cannot preempt after this method returns. */
    cpu_dsb();
    cpu_isb();
}

#endif /* INTERRUPTS_H */
