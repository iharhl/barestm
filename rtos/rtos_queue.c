#include "rtos_queue.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "system.h"

void rtos_queue_init(rtos_queue_t *q, uint32_t *buf, uint8_t depth)
{
    if (q == 0 || buf == 0 || depth == 0U) {
        system_panic();
    }
    q->buf       = buf;
    q->recv_wait = 0;
    q->send_wait = 0;
    q->depth     = depth;
    q->head      = 0U;
    q->count     = 0U;
    q->peak      = 0U;
}

/* Ring slot n places after head (wrapped). Same as (head + n) % depth */
static uint8_t ring_slot(const rtos_queue_t *q, uint32_t n)
{
    uint32_t slot = (uint32_t)q->head + n;

    if (slot >= q->depth) {
        slot -= q->depth;
    }
    return (uint8_t)slot;
}

/* Append item after the newest one. */
static void ring_push(rtos_queue_t *q, uint32_t item)
{
    q->buf[ring_slot(q, q->count)] = item;
    q->count++;
    if (q->count > q->peak) {
        q->peak = q->count;
    }
}

/* Remove and return the oldest item. The ring must not be empty. */
static uint32_t ring_pop(rtos_queue_t *q)
{
    const uint32_t item = q->buf[q->head];

    q->head = ring_slot(q, 1U);
    q->count--;
    return item;
}

bool rtos_queue_send(rtos_queue_t *q, uint32_t item, uint32_t timeout_ticks)
{
    if (q == 0) {
        system_panic();
    }
    uint32_t key = rtos_crit_enter();
    /* If a send may wait -> require a running task. */
    if (timeout_ticks != 0U) {
        rtos_require_running_task();
    }
    rtos_tcb_t *receiver = rtos_wait_dequeue(&q->recv_wait);
    /* Receiver already waiting. */
    if (receiver != 0) {
        receiver->wait_arg = item;
        rtos_wait_complete(receiver);
        RTOS_TRACE_QUEUE_SEND(q, item, timeout_ticks, true);
        rtos_crit_exit(key);
        return true;
    }
    /* No receiver -> store in the ring. */
    if (q->count < q->depth) {
        ring_push(q, item);
        RTOS_TRACE_QUEUE_SEND(q, item, timeout_ticks, true);
        rtos_crit_exit(key);
        return true;
    }
    /* Try-once does not wait. */
    if (timeout_ticks == 0U) {
        RTOS_TRACE_QUEUE_SEND(q, item, timeout_ticks, false);
        rtos_crit_exit(key);
        return false;
    }
    /*
     * The sender goes into WAITING.
     * The receiver that frees a slot moves item from wait_arg into it.
     */
    const bool sent =
        rtos_block_current_tcb(&q->send_wait, item, timeout_ticks, key);
    RTOS_TRACE_LOCKED(RTOS_TRACE_QUEUE_SEND(q, item, timeout_ticks, sent));
    return sent;
}

bool rtos_queue_recv(rtos_queue_t *q, uint32_t *item, uint32_t timeout_ticks)
{
    if (q == 0 || item == 0) {
        system_panic();
    }
    uint32_t key = rtos_crit_enter();
    rtos_require_running_task();
    if (q->count != 0U) {
        *item              = ring_pop(q);
        rtos_tcb_t *sender = rtos_wait_dequeue(&q->send_wait);
        /* Sender is waiting on full ring. */
        if (sender != 0) {
            /* Push the argument the sender waited on into the queue. */
            ring_push(q, sender->wait_arg);
            rtos_wait_complete(sender);
        }
        RTOS_TRACE_QUEUE_RECV(q, *item, timeout_ticks, true);
        rtos_crit_exit(key);
        return true;
    }
    /* Try-once does not wait. */
    if (timeout_ticks == 0U) {
        RTOS_TRACE_QUEUE_RECV(q, 0U, timeout_ticks, false);
        rtos_crit_exit(key);
        return false;
    }
    /* Empty queue -> go into WAITING. */
    const bool got =
        rtos_block_current_tcb(&q->recv_wait, 0U, timeout_ticks, key);
    if (got) {
        /* The sender left the item in this task's wait_arg. */
        *item = g_rtos_tcb_current->wait_arg;
    }
    RTOS_TRACE_LOCKED(
        RTOS_TRACE_QUEUE_RECV(q, got ? *item : 0U, timeout_ticks, got));
    return got;
}

uint8_t rtos_queue_count(const rtos_queue_t *q)
{
    if (q == 0) {
        system_panic();
    }
    return *(const volatile uint8_t *)&q->count;
}

uint8_t rtos_queue_space(const rtos_queue_t *q)
{
    if (q == 0) {
        system_panic();
    }
    return (uint8_t)(q->depth - *(const volatile uint8_t *)&q->count);
}

uint8_t rtos_queue_peak(const rtos_queue_t *q)
{
    if (q == 0) {
        system_panic();
    }
    return *(const volatile uint8_t *)&q->peak;
}
