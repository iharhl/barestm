#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

#include "cpu.h"

/*
 * Use irq_save / irq_restore for critical sections: save disables interrupts,
 * and restore reinstates the previous state, so nested sections stay safe.
 *
 * Use irq_disable / irq_enable to set the state explicitly (e.g. at startup).
 * Pair them only when interrupts were enabled on entry; otherwise irq_enable
 * could re-enable interrupts inside an enclosing critical section.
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

#endif /* INTERRUPTS_H */
