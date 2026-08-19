#ifndef RTOS_CRIT_H
#define RTOS_CRIT_H

/*
 * Host stub for rtos/rtos_crit.h. Include before production .c files so
 * RTOS_CRIT_H shadows the ARM mrs/msr implementation.
 */

#include <stdint.h>

static inline uint32_t rtos_crit_enter(void)
{
    return 0U;
}

static inline void rtos_crit_exit(uint32_t primask)
{
    (void)primask;
}

#endif /* RTOS_CRIT_H */
