#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

#include "cpu.h"
#include "scs.h"

/**
 * @file
 * @brief Interrupt masking and NVIC line control.
 *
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

/** @brief Mask interrupts (set PRIMASK). */
static ATTR_INLINE void irq_disable(void)
{
    __asm__ volatile("cpsid i" ::: "memory");
}

/** @brief Unmask interrupts (clear PRIMASK). */
static ATTR_INLINE void irq_enable(void)
{
    __asm__ volatile("cpsie i" ::: "memory");
}

/**
 * @brief Mask interrupts and return the previous state.
 *
 * @return The previous PRIMASK, for the matching irq_restore.
 */
static ATTR_INLINE uint32_t irq_save(void)
{
    uint32_t primask = cpu_get_primask();

    irq_disable();
    return primask;
}

/**
 * @brief Restore the state irq_save returned.
 *
 * @param primask Value the matching irq_save returned.
 */
static ATTR_INLINE void irq_restore(uint32_t primask)
{
    cpu_set_primask(primask);
}

/**
 * @brief Restore IRQs and call ISB.
 *
 * An interrupt that the unmask releases is taken immediately.
 *
 * @param primask Value the matching irq_save returned.
 */
static ATTR_INLINE void irq_restore_sync(uint32_t primask)
{
    cpu_set_primask(primask);
    cpu_isb();
}

/**
 * @brief Arm device IRQ so the NVIC can take it.
 *
 * @param irqn Device IRQ number, 0..31.
 */
static ATTR_INLINE void nvic_enable_irq(uint32_t irqn)
{
    NVIC_ISER[0] = (1U << irqn);
}

/**
 * @brief Drop a request the NVIC is holding for this device IRQ.
 *
 * @param irqn Device IRQ number, 0..31.
 */
static ATTR_INLINE void nvic_clear_pending_irq(uint32_t irqn)
{
    NVIC_ICPR[0] = (1U << irqn);
}

/**
 * @brief Stop the NVIC taking this device IRQ.
 *
 * @param irqn Device IRQ number, 0..31.
 */
static ATTR_INLINE void nvic_disable_irq(uint32_t irqn)
{
    NVIC_ICER[0] = (1U << irqn);
    /*
     * DSB waits until the ICER write reaches the NVIC. ISB drops
     * already-fetched instructions that sampled the line as enabled,
     * so this IRQ cannot preempt after this method returns.
     */
    cpu_dsb();
    cpu_isb();
}

#endif /* INTERRUPTS_H */
