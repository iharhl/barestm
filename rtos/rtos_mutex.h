#ifndef RTOS_MUTEX_H
#define RTOS_MUTEX_H

/*
 * Non-recursive mutex with immediate priority ceiling.
 * ceiling = highest (most urgent) base prio allowed to lock.
 * Never call from ISR. No timeout: lock waits until it is given.
 * Do not delay, yield, or wait (sem or another mutex) while holding.
 * The kernel halts if you would block with a mutex held.
 */

#include <stdint.h>

#include "rtos_task.h"

typedef struct rtos_mutex {
    uint8_t ceiling;
    rtos_tcb_t *owner;
    rtos_tcb_t *wait_head;
    rtos_tcb_t *wait_tail;
    struct rtos_mutex *held_next;
} rtos_mutex_t;

void rtos_mutex_init(rtos_mutex_t *mutex, uint8_t ceiling);
void rtos_mutex_lock(rtos_mutex_t *mutex);
void rtos_mutex_unlock(rtos_mutex_t *mutex);

#endif /* RTOS_MUTEX_H */
