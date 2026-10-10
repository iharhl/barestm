#ifndef CPU_H
#define CPU_H

#include <stdint.h>

/*
 * Host stub for core/cpu.h.
 */

static inline void cpu_nop(void) {}

static inline void cpu_wfi(void) {}

static inline void cpu_wfe(void) {}

static inline void cpu_sev(void) {}

static inline void cpu_dmb(void) {}

static inline void cpu_dsb(void) {}

static inline void cpu_isb(void) {}

static inline void cpu_bkpt(void) {}

static inline uint32_t cpu_get_primask(void)
{
    return 0U;
}

static inline void cpu_set_primask(uint32_t primask)
{
    (void)primask;
}

static inline uint32_t cpu_get_ipsr(void)
{
    return 0U;
}

static inline uint32_t cpu_get_control(void)
{
    return 0U;
}

static inline void cpu_set_control(uint32_t control)
{
    (void)control;
}

static inline uint32_t cpu_get_msp(void)
{
    return 0U;
}

static inline void cpu_set_msp(uint32_t msp)
{
    (void)msp;
}

static inline uint32_t cpu_get_psp(void)
{
    return 0U;
}

static inline void cpu_set_psp(uint32_t psp)
{
    (void)psp;
}

#endif /* CPU_H */
