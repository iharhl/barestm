#include "rtos_internal.h"

#include "crash_dump.h"
#include "rtos_crit.h"
#include "rtos_wdg.h"
#include "rtos_port.h"
#include "system.h"

#if RTOS_PRIO_COUNT > 16U
#error "s_ready_bitmap is uint16_t; RTOS_PRIO_COUNT must be 16 or less"
#endif

rtos_tcb_t *g_rtos_current;

static rtos_tcb_t *s_ready_tail[RTOS_PRIO_COUNT];
static uint16_t s_ready_bitmap;

static const rtos_task_config_t *s_tasks;
static uint8_t s_task_count;
static volatile uint32_t s_tick_count;

/* Return most urgent prio set. */
static uint8_t prio_lowest_set(uint16_t bits)
{
    /*
     * bits is never 0: idle never blocks, so bit 15 is set whenever a caller
     * runs.
     */
#if defined(__ARM_FEATURE_CLZ)
    /* ARMv7-M and later: compiles to RBIT + CLZ. */
    return (uint8_t)__builtin_ctz(bits);
#else
    /*
     * ARMv6-M has no CLZ. Bounded at 15 shifts. A De Bruijn multiply could
     * replace this for constant time.
     */
    uint8_t prio = 0U;

    while ((bits & 1U) == 0U) {
        bits = (uint16_t)(bits >> 1);
        prio++;
    }
    return prio;
#endif
}

/* Report a bad saved SP or a smashed stack guard. */
static void stack_check(const rtos_tcb_t *tcb)
{
    /*
     * Initialization paints 0xA5A5A5A5 that is not supposed to change.
     * A smashed bottom word means overflow.
     * stack_low and sp are never 0: rtos_init rejects a null stack, and
     * rtos_port_stack_init and PendSV always set sp inside it.
     */
    if (tcb->sp < tcb->stack_low || tcb->stack_low[0] != RTOS_STACK_FILL) {
        rtos_stack_overflow_cb(tcb);
    }
}

ATTR_WEAK void rtos_stack_overflow_cb(const rtos_tcb_t *tcb)
{
    crash_dump_capture(CRASH_FAULT_RTOS_STACK, (uint32_t)(uintptr_t)tcb);
}

/* Mark prio as having a ready task. */
static inline void ready_bit_set(uint8_t prio)
{
    s_ready_bitmap = (uint16_t)(s_ready_bitmap | (uint16_t)(1U << prio));
}

/* Mark prio as having no ready task. */
static inline void ready_bit_clear(uint8_t prio)
{
    s_ready_bitmap =
        (uint16_t)(s_ready_bitmap & (uint16_t)~(uint16_t)(1U << prio));
}

/* New node becomes head of the circular FIFO at tcb->run_prio. */
static inline void ready_insert_head(rtos_tcb_t *tcb)
{
    const uint8_t prio = tcb->run_prio;
    rtos_tcb_t *tail   = s_ready_tail[prio];

    if (tail == 0) {
        tcb->next          = tcb;
        s_ready_tail[prio] = tcb;
    } else {
        /*
         * Tail's next is the current head. Provided tcb takes
         * its place in the queue.
         */
        tcb->next  = tail->next;
        tail->next = tcb;
    }
    ready_bit_set(prio);
}

void rtos_ready_push(rtos_tcb_t *tcb)
{
    ready_insert_head(tcb);
    /* Circular FIFO: the node after tail is head. This node is the new tail. */
    s_ready_tail[tcb->run_prio] = tcb;
}

/* Unlink and return the head of prio's FIFO, which must be non-empty. */
static rtos_tcb_t *ready_pop(uint8_t prio)
{
    /*
     * tail is never 0: prio comes from a set bitmap bit, and a bit is set
     * only while its FIFO has a task.
     */
    rtos_tcb_t *tail = s_ready_tail[prio];
    rtos_tcb_t *tcb  = tail->next;

    if (tcb == tail) {
        s_ready_tail[prio] = 0;
        ready_bit_clear(prio);
    } else {
        tail->next = tcb->next;
    }
    tcb->next = 0;
    return tcb;
}

/* True if tcb is strictly more urgent than the current task. */
static inline bool preempts_current(const rtos_tcb_t *tcb)
{
    /*
     * g_rtos_current is never 0: callers wake a waiting or delayed task, and
     * none exists before the first switch sets current.
     */
    return tcb->run_prio < g_rtos_current->run_prio;
}

/* Mark tcb READY, clear its timeout, and append it to its FIFO. */
static inline void ready_wake(rtos_tcb_t *tcb)
{
    tcb->state       = RTOS_STATE_READY;
    tcb->delay_ticks = 0U;
    rtos_ready_push(tcb);
    RTOS_TRACE_TASK_READY(tcb);
}

void rtos_make_ready(rtos_tcb_t *tcb)
{
    ready_wake(tcb);
    /* Preempt only if strictly more urgent. Same run_prio stays FIFO. */
    if (preempts_current(tcb)) {
        rtos_port_pend_switch();
    }
}

void rtos_preempt_if_ready_higher(void)
{
    /*
     * g_rtos_current is never 0 and the bitmap never empty: the only caller,
     * rtos_mutex_unlock, runs in a user task after rtos_require_running_task,
     * so idle is not current and sits in FIFO 15.
     */
    if (prio_lowest_set(s_ready_bitmap) < g_rtos_current->run_prio) {
        rtos_port_pend_switch();
    }
}

void rtos_wait_enqueue(rtos_tcb_t **head, rtos_tcb_t *tcb)
{
    rtos_tcb_t **link = head;

    /* Insert after equals: highest priority first, FIFO within a priority. */
    while (*link != 0 && (*link)->run_prio <= tcb->run_prio) {
        link = &(*link)->next;
    }
    tcb->wait_head = head;
    tcb->next      = *link;
    *link          = tcb;
}

rtos_tcb_t *rtos_wait_dequeue(rtos_tcb_t **head)
{
    rtos_tcb_t *tcb = *head;

    if (tcb != 0) {
        *head          = tcb->next;
        tcb->next      = 0;
        tcb->wait_head = 0;
    }
    return tcb;
}

/* Remove tcb from any position in its wait queue. */
static void wait_unlink(rtos_tcb_t *tcb)
{
    /*
     * WAITING task with a wait_head stays linked until give or timeout
     * removes it.
     */
    rtos_tcb_t **link = tcb->wait_head;

    while (*link != tcb) {
        link = &(*link)->next;
    }
    *link          = tcb->next;
    tcb->next      = 0;
    tcb->wait_head = 0;
}

rtos_tcb_t *rtos_sched_next(void)
{
    rtos_tcb_t *cur = g_rtos_current;
    rtos_tcb_t *next;

    if (cur != 0) {
        stack_check(cur);
        if (cur->state == RTOS_STATE_RUNNING) {
            /* Put cur back at the FIFO head. */
            cur->state = RTOS_STATE_READY;
            ready_insert_head(cur);
        }
    }
    /*
     * The bitmap is never empty: idle never blocks, so it is either cur
     * (requeued above) or already in FIFO 15. next is never 0: ready FIFOs
     * are circular, so a non-empty one always has a head.
     */
    next = ready_pop(prio_lowest_set(s_ready_bitmap));
    stack_check(next);
    if (next != cur) {
        if (cur != 0) {
            RTOS_TRACE_TASK_SWITCHED_OUT(cur);
        }
        RTOS_TRACE_TASK_SWITCHED_IN(next);
    }
    next->state    = RTOS_STATE_RUNNING;
    g_rtos_current = next;
    return next;
}

void rtos_sched_tick(void)
{
    uint8_t need_switch = 0U;

    uint32_t key                   = rtos_crit_enter();
    const rtos_task_config_t *task = s_tasks;

    s_tick_count++;
    RTOS_TRACE_TICK(s_tick_count);
    for (uint8_t remaining = s_task_count; remaining != 0U;
         remaining--, task++) {
        rtos_tcb_t *tcb = task->tcb;

#ifdef RTOS_WDG_ENABLED
        if (tcb->wdg_remaining != 0U && --tcb->wdg_remaining == 0U) {
            rtos_wdg_expired_cb(tcb);
        }
#endif

        /*
         * This TCB is still current until PendSV. If SysTick fires after
         * rtos_delay(1) but before the switch, counting it down would
         * complete the sleep without ever blocking.
         */
        if (tcb == g_rtos_current) {
            continue;
        }
        if (tcb->state != RTOS_STATE_DELAYED &&
            tcb->state != RTOS_STATE_WAITING) {
            continue;
        }
        /*
         * delay_ticks is never 0 here: delay(0) and try-once take do not
         * block, and reaching 0 below makes the task READY.
         */
        if (tcb->delay_ticks == RTOS_WAIT_FOREVER) {
            continue;
        }
        tcb->delay_ticks--;
        if (tcb->delay_ticks != 0U) {
            continue;
        }
        if (tcb->state == RTOS_STATE_WAITING) {
            /* An event waiter is on no queue. */
            if (tcb->wait_head != 0) {
                wait_unlink(tcb);
            }
            tcb->wait_result = false; /* timeout */
            RTOS_TRACE_TASK_TIMEOUT(tcb);
        }
        ready_wake(tcb);
        if (preempts_current(tcb)) {
            need_switch = 1U;
        }
    }

    if (need_switch != 0U) {
        rtos_port_pend_switch();
    }
    rtos_crit_exit(key);
}

void rtos_require_running_task(void)
{
    if (g_rtos_current == 0 || rtos_port_in_isr() != 0U ||
        g_rtos_current->state != RTOS_STATE_RUNNING) {
        system_panic();
    }
}

void rtos_require_can_block(uint32_t primask)
{
    if (g_rtos_current->held != 0 || primask != 0U) {
        system_panic();
    }
}

void rtos_sched_init(const rtos_task_config_t *tasks, uint8_t count)
{
    s_tasks      = tasks;
    s_task_count = count;
}

uint32_t rtos_tick_count(void)
{
    return s_tick_count;
}

bool rtos_initialized(void)
{
    return s_tasks != 0;
}

uint8_t rtos_sched_task_count(void)
{
    return s_task_count;
}

const rtos_task_config_t *rtos_sched_task(uint8_t index)
{
    return &s_tasks[index];
}
