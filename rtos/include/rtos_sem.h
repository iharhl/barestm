#ifndef RTOS_SEM_H
#define RTOS_SEM_H

/**
 * @file
 * @brief Counting semaphore.
 *
 * Waiters are ordered by run_prio (smaller first); same prio stays FIFO.
 *
 * Do not wait on a semaphore while holding a mutex.
 * Do not delay, yield, or wait inside rtos_crit_enter.
 */

#include <stdbool.h>
#include <stdint.h>

#include "rtos_task.h"

/** @brief Semaphore state. Fields are kernel-owned. */
typedef struct {
    uint32_t count;        /**< available counts */
    rtos_tcb_t *wait_head; /**< prio order; same prio = FIFO */
} rtos_sem_t;

/**
 * @brief Initialize with a starting count and no waiters.
 *
 * @param sem     Semaphore to initialize.
 * @param initial Starting count.
 */
void rtos_sem_init(rtos_sem_t *sem, uint32_t initial);

/**
 * @brief Take one count, waiting up to @p timeout_ticks.
 *
 * @param sem           Semaphore to take from.
 * @param timeout_ticks Ticks to wait. 0 tries once, RTOS_WAIT_FOREVER waits
 *                      without a countdown.
 *
 * @retval true  Taken.
 * @retval false Timed out, or the single try failed.
 */
bool rtos_sem_take(rtos_sem_t *sem, uint32_t timeout_ticks);

/**
 * @brief Wake the first waiter (if any), else add one count.
 *
 * @param sem Semaphore to give to.
 *
 * @note Callable from main, a task, or an ISR.
 */
void rtos_sem_give(rtos_sem_t *sem);

#endif /* RTOS_SEM_H */
