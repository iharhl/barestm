#ifndef RTOS_SEM_H
#define RTOS_SEM_H

/*
 * Counting semaphore. take with timeout 0 tries once.
 * RTOS_WAIT_FOREVER waits without a tick countdown.
 * Waiters are ordered by run_prio (smaller first); same prio stays FIFO.
 * Shared data uses a mutex.
 * rtos_sem_give_from_isr may run from IRQ; it only pends PendSV.
 * Do not wait on a semaphore while holding a mutex.
 * Do not delay, yield, or wait inside rtos_crit_enter.
 */

#include <stdint.h>

#include "rtos_task.h"

typedef struct {
    uint32_t count;
    rtos_tcb_t *wait_head; /* prio order; same prio = FIFO */
    rtos_tcb_t *wait_tail;
} rtos_sem_t;

void rtos_sem_init(rtos_sem_t *sem, uint32_t initial);
int rtos_sem_take(rtos_sem_t *sem, uint32_t timeout_ticks);
void rtos_sem_give(rtos_sem_t *sem);
void rtos_sem_give_from_isr(rtos_sem_t *sem);

#endif /* RTOS_SEM_H */
