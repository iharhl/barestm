#ifndef RTOS_MUTEX_H
#define RTOS_MUTEX_H

/*
 * Non-recursive mutex with immediate priority ceiling.
 * ceiling = highest (most urgent) base prio allowed to lock.
 * Never call from ISR. Lock of a free mutex never waits; lock while
 * owned is a ceiling/config bug and calls system_panic().
 * Do not delay, yield, or wait on a semaphore while holding.
 * Avoid holding multiple mutexes at once. If nesting is necessary, unlock
 * them in reverse lock order (LIFO).
 * The kernel halts if you would block with a mutex held.
 */

#include <stdint.h>

#include "rtos_task.h"

typedef struct rtos_mutex {
    uint8_t ceiling;    /* most urgent base prio allowed to lock, 0-14 */
    uint8_t saved_prio; /* previous running priority, restored on LIFO unlock */
    rtos_tcb_t *owner;
    struct rtos_mutex *held_next; /* per-task stack of owned mutexes */
} rtos_mutex_t;

void rtos_mutex_init(rtos_mutex_t *mutex, uint8_t ceiling);
void rtos_mutex_lock(rtos_mutex_t *mutex);
void rtos_mutex_unlock(rtos_mutex_t *mutex);

#endif /* RTOS_MUTEX_H */
