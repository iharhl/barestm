#ifndef RTOS_TRACE_CONFIG_H
#define RTOS_TRACE_CONFIG_H

/*
 * Host trace header for rtos_test: every kernel hook appends one event to a
 * log the test reads back. The ISR hooks stay empty as the host port has no
 * SysTick handler. The switch, block, and mutex hooks also record the state
 * rtos_trace.h promises a hook can read.
 */

#include <stdint.h>

enum trace_id {
    TR_SWITCHED_OUT,
    TR_SWITCHED_IN,
    TR_READY,
    TR_BLOCK,
    TR_TIMEOUT,
    TR_TICK,
    TR_DELAY_UNTIL,
    TR_SEM_GIVE,
    TR_SEM_TAKE,
    TR_MUTEX_LOCK,
    TR_MUTEX_UNLOCK,
    TR_EVENT_SET,
    TR_EVENT_WAIT,
    TR_QUEUE_SEND,
    TR_QUEUE_RECV,
};

/*
 * Append an event: obj is the task or object, a-c the hook's other
 * arguments in order (0 when unused). Defined by the test.
 */
void trace_host_record(
    enum trace_id id, const void *obj, uint32_t a, uint32_t b, uint32_t c);

#define RTOS_TRACE_TASK_SWITCHED_OUT(tcb) \
    trace_host_record(TR_SWITCHED_OUT, (tcb), (tcb)->state, 0U, 0U)
#define RTOS_TRACE_TASK_SWITCHED_IN(tcb)     \
    trace_host_record(TR_SWITCHED_IN, (tcb), \
                      (uint32_t)(uintptr_t)rtos_task_self(), 0U, 0U)
#define RTOS_TRACE_TASK_READY(tcb) \
    trace_host_record(TR_READY, (tcb), 0U, 0U, 0U)
#define RTOS_TRACE_TASK_BLOCK(tcb, wait_list, timeout_ticks)             \
    trace_host_record(TR_BLOCK, (tcb), (uint32_t)(uintptr_t)(wait_list), \
                      (timeout_ticks), (tcb)->state)
#define RTOS_TRACE_TASK_TIMEOUT(tcb) \
    trace_host_record(TR_TIMEOUT, (tcb), 0U, 0U, 0U)
#define RTOS_TRACE_TICK(tick_count) \
    trace_host_record(TR_TICK, 0, (tick_count), 0U, 0U)
#define RTOS_TRACE_DELAY_UNTIL(wake, period, ok) \
    trace_host_record(TR_DELAY_UNTIL, 0, (wake), (period), (ok))
#define RTOS_TRACE_SEM_GIVE(sem) \
    trace_host_record(TR_SEM_GIVE, (sem), 0U, 0U, 0U)
#define RTOS_TRACE_SEM_TAKE(sem, timeout_ticks, ok) \
    trace_host_record(TR_SEM_TAKE, (sem), (timeout_ticks), (ok), 0U)
#define RTOS_TRACE_MUTEX_LOCK(mutex)                               \
    trace_host_record(TR_MUTEX_LOCK, (mutex), (mutex)->saved_prio, \
                      rtos_task_self()->run_prio, 0U)
#define RTOS_TRACE_MUTEX_UNLOCK(mutex)                               \
    trace_host_record(TR_MUTEX_UNLOCK, (mutex), (mutex)->saved_prio, \
                      rtos_task_self()->run_prio, 0U)
#define RTOS_TRACE_EVENT_SET(tcb, bits) \
    trace_host_record(TR_EVENT_SET, (tcb), (bits), 0U, 0U)
#define RTOS_TRACE_EVENT_WAIT(mask, timeout_ticks, matched) \
    trace_host_record(TR_EVENT_WAIT, 0, (mask), (timeout_ticks), (matched))
#define RTOS_TRACE_QUEUE_SEND(q, item, timeout_ticks, ok) \
    trace_host_record(TR_QUEUE_SEND, (q), (item), (timeout_ticks), (ok))
#define RTOS_TRACE_QUEUE_RECV(q, item, timeout_ticks, ok) \
    trace_host_record(TR_QUEUE_RECV, (q), (item), (timeout_ticks), (ok))

#endif /* RTOS_TRACE_CONFIG_H */
