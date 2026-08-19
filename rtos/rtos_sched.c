#include "rtos_internal.h"

#include "rtos_crit.h"
#include "rtos_miss.h"
#include "rtos_port.h"
#include "system.h"

#if RTOS_PRIO_COUNT > 16U
#error "s_ready_bitmap is uint16_t; RTOS_PRIO_COUNT must be 16 or less"
#endif

rtos_tcb_t *g_rtos_current;

static rtos_tcb_t *s_ready_head[RTOS_PRIO_COUNT];
static rtos_tcb_t *s_ready_tail[RTOS_PRIO_COUNT];
static uint16_t s_ready_bitmap;

static rtos_tcb_t *s_registry[RTOS_REGISTRY_MAX];
static uint8_t s_registry_count;
static uint8_t s_user_count;
static uint8_t s_started;

static uint8_t prio_lowest_set(uint16_t bits)
{
    uint8_t prio = 0U;

    while ((bits & 1U) == 0U) {
        bits = (uint16_t)(bits >> 1);
        prio++;
    }
    return prio;
}

void rtos_ready_push(rtos_tcb_t *tcb)
{
    const uint8_t prio = tcb->run_prio;

    tcb->next = 0;
    if (s_ready_tail[prio] == 0) {
        s_ready_head[prio] = tcb;
        s_ready_tail[prio] = tcb;
        s_ready_bitmap     = (uint16_t)(s_ready_bitmap | (uint16_t)(1U << prio));
    } else {
        s_ready_tail[prio]->next = tcb;
        s_ready_tail[prio]       = tcb;
    }
}

void rtos_ready_push_head(rtos_tcb_t *tcb)
{
    const uint8_t prio = tcb->run_prio;

    tcb->next          = s_ready_head[prio];
    s_ready_head[prio] = tcb;
    if (s_ready_tail[prio] == 0) {
        s_ready_tail[prio] = tcb;
    }
    s_ready_bitmap = (uint16_t)(s_ready_bitmap | (uint16_t)(1U << prio));
}

static rtos_tcb_t *ready_pop(uint8_t prio)
{
    rtos_tcb_t *tcb = s_ready_head[prio];

    s_ready_head[prio] = tcb->next;
    if (s_ready_head[prio] == 0) {
        s_ready_tail[prio] = 0;
        s_ready_bitmap =
            (uint16_t)(s_ready_bitmap & (uint16_t)~(uint16_t)(1U << prio));
    }
    tcb->next = 0;
    return tcb;
}

void rtos_make_ready(rtos_tcb_t *tcb)
{
    tcb->state       = RTOS_ST_READY;
    tcb->delay_ticks = 0U;
    rtos_ready_push(tcb);
    rtos_preempt_if_higher(tcb);
}

void rtos_preempt_if_higher(const rtos_tcb_t *tcb)
{
    if (g_rtos_current != 0 && tcb->run_prio < g_rtos_current->run_prio) {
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
    if (*tail == 0) {
        *head = tcb;
        *tail = tcb;
    } else {
        (*tail)->wait_next = tcb;
        *tail              = tcb;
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

void rtos_wait_unlink(rtos_tcb_t *tcb)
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
    uint8_t prio;
    rtos_tcb_t *next;

    if (g_rtos_current != 0 && g_rtos_current->state == RTOS_ST_RUNNING) {
        g_rtos_current->state = RTOS_ST_READY;
        rtos_ready_push_head(g_rtos_current);
    }
    if (s_ready_bitmap == 0U) {
        system_halt();
    }
    prio           = prio_lowest_set(s_ready_bitmap);
    next           = ready_pop(prio);
    next->state    = RTOS_ST_RUNNING;
    g_rtos_current = next;
    return next;
}

void rtos_sched_tick(void)
{
    uint32_t key;
    uint8_t i;
    uint8_t need_switch = 0U;

    key = rtos_crit_enter();

    if (g_rtos_current != 0 && g_rtos_current->state == RTOS_ST_RUNNING &&
        g_rtos_current->budget_ticks != 0U) {
        g_rtos_current->used_ticks++;
        if (g_rtos_current->used_ticks == g_rtos_current->budget_ticks) {
            rtos_tcb_t *missed = g_rtos_current;

            rtos_crit_exit(key);
            rtos_on_deadline_miss(missed);
            key = rtos_crit_enter();
        }
    }

    for (i = 0U; i < s_registry_count; i++) {
        rtos_tcb_t *tcb = s_registry[i];

        if (tcb == g_rtos_current) {
            continue;
        }
        if (tcb->state != RTOS_ST_DELAYED && tcb->state != RTOS_ST_WAITING) {
            continue;
        }
        if (tcb->delay_ticks == 0U || tcb->delay_ticks == RTOS_WAIT_FOREVER) {
            continue;
        }
        tcb->delay_ticks--;
        if (tcb->delay_ticks != 0U) {
            continue;
        }
        if (tcb->state == RTOS_ST_WAITING) {
            rtos_wait_unlink(tcb);
            tcb->wait_result = 0U;
        }
        tcb->state = RTOS_ST_READY;
        rtos_ready_push(tcb);
        if (g_rtos_current != 0 && tcb->run_prio < g_rtos_current->run_prio) {
            need_switch = 1U;
        }
    }

    if (need_switch != 0U) {
        rtos_port_pend_switch();
    }
    rtos_crit_exit(key);
}

void rtos_require_task_context(void)
{
    if (s_started == 0U || g_rtos_current == 0 || rtos_port_in_isr() != 0U ||
        g_rtos_current->state != RTOS_ST_RUNNING) {
        system_halt();
    }
}

void rtos_budget_new_job(void)
{
    g_rtos_current->used_ticks = 0U;
}

void rtos_task_register(rtos_tcb_t *tcb, uint8_t user)
{
    if (s_started != 0U) {
        system_halt();
    }
    if (s_registry_count >= RTOS_REGISTRY_MAX) {
        system_halt();
    }
    if (user != 0U) {
        if (s_user_count >= RTOS_TASK_MAX) {
            system_halt();
        }
        s_user_count++;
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
    s_user_count     = 0U;
    s_started        = 0U;
    for (i = 0U; i < RTOS_PRIO_COUNT; i++) {
        s_ready_head[i] = 0;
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
    (void)rtos_sched_next();
}

uint16_t rtos_ready_bitmap(void)
{
    return s_ready_bitmap;
}

rtos_tcb_t *rtos_ready_head(uint8_t prio)
{
    return s_ready_head[prio];
}

uint8_t rtos_started(void)
{
    return s_started;
}
#endif /* RTOS_HOST_TEST */
