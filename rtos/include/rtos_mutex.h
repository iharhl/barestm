#ifndef RTOS_MUTEX_H
#define RTOS_MUTEX_H

/**
 * @file
 * @brief Non-recursive mutex with immediate priority ceiling.
 *
 * ceiling = highest (most urgent) base prio allowed to lock.
 * Never call from ISR.
 *
 * Do not delay, yield, or wait on a semaphore, event, or queue while holding.
 * Avoid holding multiple mutexes at once. If nesting is necessary, unlock
 * them in reverse lock order (LIFO).
 *
 * The kernel halts if task is blocked with a mutex held.
 */

#include <stdint.h>

#include "rtos_task.h"

/** @brief Mutex state. Fields are kernel-owned. */
typedef struct rtos_mutex {
    uint8_t ceiling; /**< most urgent base prio allowed to lock, 0-14 */
    uint8_t saved_prio; /**< previous running prio, restored on LIFO unlock */
    rtos_tcb_t *owner;            /**< locking task, 0 when free */
    struct rtos_mutex *held_next; /**< per-task stack of owned mutexes */
} rtos_mutex_t;

/**
 * @brief Initialize an unowned mutex.
 *
 * @param mutex   Mutex to initialize.
 * @param ceiling Most urgent base prio allowed to lock. Above 14 halts.
 */
void rtos_mutex_init(rtos_mutex_t *mutex, uint8_t ceiling);

/**
 * @brief Lock a free mutex and raise run_prio to its ceiling.
 *
 * Halts if owned, or if the task's base prio is more urgent than the ceiling.
 *
 * @param mutex Mutex to lock.
 */
void rtos_mutex_lock(rtos_mutex_t *mutex);

/**
 * @brief Unlock the mutex the running task locked last and restore run_prio.
 *
 * A ready task that is now more urgent preempts. Any other mutex halts.
 *
 * @param mutex Mutex to unlock.
 */
void rtos_mutex_unlock(rtos_mutex_t *mutex);

#endif /* RTOS_MUTEX_H */
