#include "rtos_internal.h"

#include "rtos_crit.h"
#include "rtos_miss.h"
#include "rtos_port.h"
#include "system.h"

#if RTOS_PRIO_COUNT > 16U
#error "s_ready_bitmap is uint16_t; RTOS_PRIO_COUNT must be 16 or less"
#endif

rtos_tcb_t *g_rtos_current;

static rtos_tcb_t *s_ready_tail[RTOS_PRIO_COUNT];
static uint16_t s_ready_bitmap;

static rtos_tcb_t *s_registry[RTOS_REGISTRY_MAX];
static uint8_t s_registry_count;
static uint8_t s_started;

/* Ready bitmap: bit 0 is prio 0 (most urgent). First set bit wins. */
static uint8_t prio_lowest_set(uint16_t bits)
{
    uint8_t prio = 0U;

    if (bits == 0U) {
        system_halt();
        return 0U;
    }
    while ((bits & 1U) == 0U) {
        bits = (uint16_t)(bits >> 1);
        prio++;
    }
    return prio;
}

static void stack_check(const rtos_tcb_t *tcb)
{
    /* Create paints 0xA5A5A5A5; a smashed bottom word means overflow. */
    if (tcb->stack_low == 0 || tcb->sp == 0 || tcb->sp < tcb->stack_low ||
        tcb->stack_low[0] != RTOS_STACK_FILL) {
        system_halt();
    }
}

static inline void ready_bit_set(uint8_t prio)
{
    s_ready_bitmap = (uint16_t)(s_ready_bitmap | (uint16_t)(1U << prio));
}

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

static rtos_tcb_t *ready_pop(uint8_t prio)
{
    rtos_tcb_t *tail = s_ready_tail[prio];
    rtos_tcb_t *tcb;

    if (tail == 0) {
        system_halt();
        return 0;
    }
    tcb = tail->next;

    if (tcb == tail) {
        s_ready_tail[prio] = 0;
        ready_bit_clear(prio);
    } else {
        tail->next = tcb->next;
    }
    tcb->next = 0;
    return tcb;
}

static inline uint8_t preempts_current(const rtos_tcb_t *tcb)
{
    return (g_rtos_current != 0 && tcb->run_prio < g_rtos_current->run_prio)
               ? 1U
               : 0U;
}

static inline void ready_wake(rtos_tcb_t *tcb)
{
    tcb->state       = RTOS_STATE_READY;
    tcb->delay_ticks = 0U;
    rtos_ready_push(tcb);
}

void rtos_make_ready(rtos_tcb_t *tcb)
{
    ready_wake(tcb);
    /* Preempt only if strictly more urgent. Same run_prio stays FIFO. */
    if (preempts_current(tcb) != 0U) {
        rtos_port_pend_switch();
    }
}

void rtos_preempt_if_ready_higher(void)
{
    uint8_t top;

    if (g_rtos_current == 0 || s_ready_bitmap == 0U) {
        return;
    }
    top = prio_lowest_set(s_ready_bitmap);
    if (top < g_rtos_current->run_prio) {
        rtos_port_pend_switch();
    }
}

void rtos_wait_enqueue(rtos_tcb_t **head, rtos_tcb_t **tail, rtos_tcb_t *tcb)
{
    tcb->wait_next = 0;
    tcb->wait_head = head;
    tcb->wait_tail = tail;
    if (*head == 0) {
        *head = tcb;
        *tail = tcb;
        return;
    }
    /* Smaller prio first. Equal prio stays FIFO (insert after equals). */
    rtos_tcb_t *prev = 0;
    rtos_tcb_t *cur  = *head;
    while (cur != 0 && cur->run_prio <= tcb->run_prio) {
        prev = cur;
        cur  = cur->wait_next;
    }
    if (prev == 0) {
        tcb->wait_next = *head;
        *head          = tcb;
    } else {
        tcb->wait_next  = prev->wait_next;
        prev->wait_next = tcb;
    }
    if (tcb->wait_next == 0) {
        *tail = tcb;
    }
}

rtos_tcb_t *rtos_wait_dequeue(rtos_tcb_t **head, rtos_tcb_t **tail)
{
    rtos_tcb_t *tcb = *head;

    if (tcb == 0) {
        return 0;
    }
    *head = tcb->wait_next;
    if (*head == 0) {
        *tail = 0;
    }
    tcb->wait_next = 0;
    tcb->wait_head = 0;
    tcb->wait_tail = 0;
    return tcb;
}

static void wait_unlink(rtos_tcb_t *tcb)
{
    rtos_tcb_t *prev = 0;
    rtos_tcb_t *cur;
    rtos_tcb_t **head;
    rtos_tcb_t **tail;

    head = tcb->wait_head;
    tail = tcb->wait_tail;
    if (head == 0) {
        return;
    }
    cur = *head;
    while (cur != 0) {
        if (cur == tcb) {
            if (prev == 0) {
                *head = tcb->wait_next;
            } else {
                prev->wait_next = tcb->wait_next;
            }
            if (*tail == tcb) {
                *tail = prev;
            }
            break;
        }
        prev = cur;
        cur  = cur->wait_next;
    }
    tcb->wait_next = 0;
    tcb->wait_head = 0;
    tcb->wait_tail = 0;
}

rtos_tcb_t *rtos_sched_next(void)
{
    rtos_tcb_t *cur = g_rtos_current;
    rtos_tcb_t *next;
    uint8_t prio;

    if (cur != 0) {
        stack_check(cur);
        if (cur->state == RTOS_STATE_RUNNING) {
            /* Stolen, not blocked: put it back at the FIFO head. */
            cur->state = RTOS_STATE_READY;
            ready_insert_head(cur);
        }
    }
    if (s_ready_bitmap == 0U) {
        /* Idle is always ready. An empty bitmap is a kernel bug. */
        system_halt();
        return g_rtos_current;
    }
    prio = prio_lowest_set(s_ready_bitmap);
    next = ready_pop(prio);
    if (next == 0) {
        system_halt();
        return g_rtos_current;
    }
    stack_check(next);
    next->state    = RTOS_STATE_RUNNING;
    g_rtos_current = next;
    return next;
}

void rtos_sched_tick(void)
{
    uint8_t need_switch = 0U;

    uint32_t key    = rtos_crit_enter();
    rtos_tcb_t *cur = g_rtos_current;

    if (cur != 0 && cur->state == RTOS_STATE_RUNNING &&
        cur->budget_ticks != 0U) {
        cur->used_ticks++;
        if (cur->used_ticks == cur->budget_ticks) {
            /*
             * Hook runs from SysTick with IRQs unmasked. It must not
             * delay, take a mutex, or otherwise block.
             */
            rtos_crit_exit(key);
            rtos_on_deadline_miss(cur);
            key = rtos_crit_enter();
        }
    }

    for (uint8_t i = 0U; i < s_registry_count; i++) {
        rtos_tcb_t *tcb = s_registry[i];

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
        if (tcb->delay_ticks == 0U || tcb->delay_ticks == RTOS_WAIT_FOREVER) {
            continue;
        }
        tcb->delay_ticks--;
        if (tcb->delay_ticks != 0U) {
            continue;
        }
        if (tcb->state == RTOS_STATE_WAITING) {
            wait_unlink(tcb);
            tcb->wait_result = 0U; /* timeout */
        }
        ready_wake(tcb);
        if (preempts_current(tcb) != 0U) {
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
    /*
     * The caller must be the RUNNING task after start, not an ISR.
     * A wait that has not switched yet is already DELAYED or WAITING.
     */
    if (s_started == 0U || g_rtos_current == 0 || rtos_port_in_isr() != 0U ||
        g_rtos_current->state != RTOS_STATE_RUNNING) {
        system_halt();
    }
}

void rtos_require_can_block(uint32_t primask)
{
    /*
     * Blocking paths pend PendSV and restore PRIMASK. A held mutex
     * leaves the ceiling asleep on delay, or can deadlock a giver on
     * sem take. A nested rtos_crit_enter would skip the switch.
     */
    if (g_rtos_current->held != 0 || primask != 0U) {
        system_halt();
    }
}

void rtos_budget_new_job(void)
{
    /* used_ticks is a per-job cap, reset on delay(n>0) and sem take. */
    g_rtos_current->used_ticks = 0U;
}

uint8_t rtos_task_known(const rtos_tcb_t *tcb)
{
    uint8_t i;

    for (i = 0U; i < s_registry_count; i++) {
        if (s_registry[i] == tcb) {
            return 1U;
        }
    }
    return 0U;
}

void rtos_task_register(rtos_tcb_t *tcb)
{
    /* First PendSV discards main()'s stack. Create only before start. */
    if (s_started != 0U) {
        system_halt();
        return;
    }
    if (s_registry_count >= RTOS_REGISTRY_MAX) {
        system_halt();
        return;
    }
    if (rtos_task_known(tcb) != 0U) {
        system_halt();
        return;
    }
    /* User creates fill RTOS_TASK_MAX. Idle at prio 15 is the extra slot. */
    if (s_registry_count >= RTOS_TASK_MAX && tcb->prio != RTOS_PRIO_LOWEST) {
        system_halt();
        return;
    }
    s_registry[s_registry_count] = tcb;
    s_registry_count++;
}

void rtos_mark_started(void)
{
    s_started = 1U;
}

#if defined(RTOS_HOST_TEST)
void rtos_host_reset(void)
{
    uint8_t i;

    g_rtos_current   = 0;
    s_ready_bitmap   = 0U;
    s_registry_count = 0U;
    s_started        = 0U;
    rtos_host_clear_pend();
    for (i = 0U; i < RTOS_PRIO_COUNT; i++) {
        s_ready_tail[i] = 0;
    }
    for (i = 0U; i < RTOS_REGISTRY_MAX; i++) {
        s_registry[i] = 0;
    }
}

void rtos_host_start(void)
{
    s_started      = 1U;
    g_rtos_current = 0;
    (void)rtos_sched_next();
}

void rtos_host_switch(void)
{
    rtos_host_clear_pend();
    (void)rtos_sched_next();
}

uint16_t rtos_ready_bitmap(void)
{
    return s_ready_bitmap;
}

rtos_tcb_t *rtos_ready_head(uint8_t prio)
{
    rtos_tcb_t *tail = s_ready_tail[prio];

    if (tail == 0) {
        return 0;
    }
    return tail->next;
}

uint8_t rtos_started(void)
{
    return s_started;
}
#endif /* RTOS_HOST_TEST */
