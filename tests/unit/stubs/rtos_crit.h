#ifndef RTOS_CRIT_H
#define RTOS_CRIT_H

/*
 * Host stub for rtos/rtos_crit.h. Include before production .c files so
 * RTOS_CRIT_H shadows the ARM mrs/msr implementation.
 *
 * Tracks a fake PRIMASK so nested rtos_crit_enter returns nonzero, matching
 * the ARM save/restore contract.
 */

#include <stdint.h>

static uint32_t s_host_primask;

static inline uint32_t rtos_crit_enter(void)
{
    uint32_t prev = s_host_primask;

    s_host_primask = 1U;
    return prev;
}

static inline void rtos_crit_exit(uint32_t primask)
{
    s_host_primask = primask;
}

static inline void rtos_crit_exit_sync(uint32_t primask)
{
    rtos_crit_exit(primask);
}

static inline void rtos_host_crit_reset(void)
{
    s_host_primask = 0U;
}

#endif /* RTOS_CRIT_H */
