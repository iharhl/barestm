#ifndef RTOS_SEM_H
#define RTOS_SEM_H

/*
 * Counting semaphore.
 *
 * Waiters are ordered by run_prio (smaller first); same prio stays FIFO.
 *
 * Do not wait on a semaphore while holding a mutex.
 * Do not delay, yield, or wait inside rtos_crit_enter.
 */

#include <stdbool.h>
#include <stdint.h>

#include "rtos_task.h"

typedef struct {
    uint32_t count;
    rtos_tcb_t *wait_head; /* prio order; same prio = FIFO */
} rtos_sem_t;

/* Initialize with a starting count and no waiters. */
void rtos_sem_init(rtos_sem_t *sem, uint32_t initial);

/* Take one count, waiting up to timeout_ticks. Timeout of 0
 * tries once; RTOS_WAIT_FOREVER waits without a countdown.
 *
 * Returns true if taken, false on timeout or a failed try.
 */
bool rtos_sem_take(rtos_sem_t *sem, uint32_t timeout_ticks);

/* Wake the first waiter (if any), else add one count. */
void rtos_sem_give(rtos_sem_t *sem);

/* Wake the first waiter (if any) for ISR context.
 * Halts if called from a task.
 */
void rtos_sem_give_from_isr(rtos_sem_t *sem);

#endif /* RTOS_SEM_H */
