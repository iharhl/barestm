#include "rtos_queue.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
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

/* Wait on wait_head with wait_arg in the TCB, then return the wait result. */
static bool queue_block(rtos_tcb_t **wait_head,
                        uint32_t wait_arg,
                        uint32_t timeout_ticks,
                        uint32_t key)
{
    rtos_tcb_t *cur = g_rtos_current;

    rtos_require_can_block(key);
    cur->state       = RTOS_STATE_WAITING;
    cur->delay_ticks = timeout_ticks;
    cur->wait_arg    = wait_arg;
    rtos_wait_enqueue(wait_head, cur);
    RTOS_TRACE_TASK_BLOCK(cur, wait_head, timeout_ticks);
    rtos_port_pend_switch();
    /*
     * Sync to take PendSV before reading the result. A hand-over or timeout
     * writes it while this task is switched out.
     */
    rtos_crit_exit_sync(key);
    return cur->wait_result;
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
        receiver->wait_arg    = item;
        receiver->wait_result = true;
        rtos_make_ready(receiver);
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
    /* Timeout. */
    if (timeout_ticks == 0U) {
        RTOS_TRACE_QUEUE_SEND(q, item, timeout_ticks, false);
        rtos_crit_exit(key);
        return false;
    }
    /*
     * The sender goes into WAITING.
     * The receiver that frees a slot moves item from wait_arg into it.
     */
    const bool sent = queue_block(&q->send_wait, item, timeout_ticks, key);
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
        /* Retrieve the oldest item. */
        *item = q->buf[q->head];
        /* Shift head to the next item in the queue. */
        q->head = ring_slot(q, 1U);
        /* Update count of the items. */
        q->count--;
        rtos_tcb_t *sender = rtos_wait_dequeue(&q->send_wait);
        /* Sender is waiting on full ring. */
        if (sender != 0) {
            /* Push the argument the sender waited on into the queue. */
            ring_push(q, sender->wait_arg);
            sender->wait_result = true;
            rtos_make_ready(sender);
        }
        RTOS_TRACE_QUEUE_RECV(q, *item, timeout_ticks, true);
        rtos_crit_exit(key);
        return true;
    }
    /* Timeout. */
    if (timeout_ticks == 0U) {
        RTOS_TRACE_QUEUE_RECV(q, 0U, timeout_ticks, false);
        rtos_crit_exit(key);
        return false;
    }
    /* Empty queue -> go into WAITING. */
    const bool got = queue_block(&q->recv_wait, 0U, timeout_ticks, key);
    if (got) {
        /* The sender left the item in this task's wait_arg. */
        *item = g_rtos_current->wait_arg;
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
