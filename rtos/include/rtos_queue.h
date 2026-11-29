#ifndef RTOS_QUEUE_H
#define RTOS_QUEUE_H

/*
 * Queue of 32-bit items in a caller-provided ring.
 *
 * Do not wait on a queue while holding a mutex or inside rtos_crit_enter.
 */

#include <stdbool.h>
#include <stdint.h>

#include "rtos_task.h"

/* Fields are kernel-owned; use the calls below. */
typedef struct {
    uint32_t *buf;
    rtos_tcb_t *recv_wait; /* receivers waiting (the ring is empty) */
    rtos_tcb_t *send_wait; /* senders waiting (the ring is full) */
    uint8_t depth;         /* size of buf */
    uint8_t head;          /* index of the oldest item */
    uint8_t count;         /* number of items in buf */
    uint8_t peak;          /* most items buf has held since init */
} rtos_queue_t;

/* Initialize empty queue with buf[depth]. */
void rtos_queue_init(rtos_queue_t *q, uint32_t *buf, uint8_t depth);

/* Send item to the queue. Waits up to timeout_ticks for a free slot.
 * Timeout of 0 tries once, RTOS_WAIT_FOREVER waits without a countdown.
 * With timeout 0 it never blocks and can be called from any context.
 * A nonzero timeout is for the running task only.
 *
 * Returns true if sent, false on timeout or a failed try.
 */
bool rtos_queue_send(rtos_queue_t *q, uint32_t item, uint32_t timeout_ticks);

/* Receive the oldest item into *item, waiting up to timeout_ticks. Timeout
 * of 0 tries once, RTOS_WAIT_FOREVER waits without a countdown. Can be called
 * from a task context only.
 *
 * Returns true if received, false on timeout or a failed try.
 */
bool rtos_queue_recv(rtos_queue_t *q, uint32_t *item, uint32_t timeout_ticks);

/* Items stored in the ring. */
uint8_t rtos_queue_count(const rtos_queue_t *q);

/* Free slots in the ring. */
uint8_t rtos_queue_space(const rtos_queue_t *q);

/* Most items the ring has held since init. An item that goes straight to a
 * waiting receiver never enters the ring, so it does not count.
 */
uint8_t rtos_queue_peak(const rtos_queue_t *q);

#endif /* RTOS_QUEUE_H */
