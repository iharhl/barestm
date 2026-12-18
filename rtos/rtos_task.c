#include "rtos_task.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
#include "system.h"

static rtos_tcb_t s_idle_tcb;
/* 128 B: idle call frames + 64 B saved context + guard/alignment headroom. */
static uint32_t s_idle_stack[32] ATTR_ALIGNED(8);

void rtos_task_exit(void)
{
    system_panic();
}

/* Idle task: runs when nothing else is ready. */
static void idle_fn(void *arg)
{
    (void)arg;
    for (;;) {
        rtos_port_idle();
    }
}

/* Paint the stack with RTOS_STACK_FILL. The lowest word is the guard. */
static void stack_fill(void *stack, uint32_t stack_bytes)
{
    uint32_t *p = (uint32_t *)stack;
    uint32_t n  = stack_bytes / 4U;

    for (uint32_t i = 0U; i < n; i++) {
        p[i] = RTOS_STACK_FILL;
    }
}

/*
 * Return true if the task's pointers, stack size and alignment are valid and
 * the TCB is unused.
 */
static bool task_config_ok(const rtos_tcb_t *tcb,
                           void (*fn)(void *),
                           const void *stack,
                           uint32_t stack_bytes)
{
    /* Invalid pointers. */
    if (tcb == 0 || fn == 0 || stack == 0) {
        return false;
    }
    /* Stack size too small. */
    if (stack_bytes < RTOS_STACK_MIN_SIZE) {
        return false;
    }
    /* AAPCS: PSP frames are 8-byte aligned. */
    if ((((uintptr_t)stack) & 7U) != 0U) {
        return false;
    }
    if ((stack_bytes & 7U) != 0U) {
        return false;
    }
    /*
     * A TCB listed twice in the table would be queued twice and corrupt
     * the ready FIFOs.
     */
    if (tcb->state != RTOS_STATE_INACTIVE) {
        return false;
    }
    return true;
}

/* Set up the TCB and first stack frame, then queue the task as READY. */
static void task_init(rtos_tcb_t *tcb,
                      void (*fn)(void *),
                      void *arg,
                      void *stack,
                      uint32_t stack_bytes,
                      uint8_t prio)
{
    tcb->stack_low   = (uint32_t *)stack;
    tcb->next        = 0;
    tcb->wait_head   = 0;
    tcb->held        = 0;
    tcb->delay_ticks = 0U;
    tcb->event_bits  = 0U;
    tcb->wait_arg    = 0U;
#ifdef RTOS_WDG_ENABLED
    tcb->wdg_period    = 0U;
    tcb->wdg_remaining = 0U;
#endif
    tcb->prio        = prio;
    tcb->run_prio    = prio;
    tcb->state       = RTOS_STATE_READY;
    tcb->wait_result = false;

    stack_fill(stack, stack_bytes);
    rtos_port_stack_init(tcb, fn, arg, stack, stack_bytes);
    rtos_ready_fifo_push_back(tcb);
}

void rtos_init(const rtos_task_config_t *tasks, size_t count)
{
    if (tasks == 0 || count == 0U || count > UINT8_MAX || rtos_initialized() ||
        rtos_port_in_isr() != 0U) {
        system_panic();
    }
    /*
     * One pass: a bad entry halts, so the entries already set up never run.
     * task_init leaves each TCB READY, so a TCB listed twice fails the
     * inactive check on its second entry.
     */
    for (size_t i = 0U; i < count; i++) {
        const rtos_task_config_t *task = &tasks[i];
        if (task->prio > RTOS_PRIO_USER_LOWEST ||
            !task_config_ok(task->tcb, task->fn, task->stack,
                            task->stack_bytes)) {
            system_panic();
        }
        task_init(task->tcb, task->fn, task->arg, task->stack,
                  task->stack_bytes, task->prio);
    }
    rtos_sched_init(tasks, (uint8_t)count);
}

void rtos_start(void)
{
    if (!rtos_initialized() || g_rtos_tcb_current != 0 ||
        rtos_port_in_isr() != 0U) {
        system_panic();
    }
    /*
     * Hold IRQs until SysTick and the first PendSV are armed. This lock is
     * never exited; rtos_port_start() unmasks with cpsie i.
     */
    (void)rtos_crit_enter();
    task_init(&s_idle_tcb, idle_fn, 0, s_idle_stack, sizeof(s_idle_stack),
              RTOS_PRIO_LOWEST);
    /*
     * g_rtos_tcb_current is 0 (checked above), so the first PendSV skips the
     * save and just pops the first task.
     */
    rtos_port_start();
}

/* Mark current tcb DELAYED for ticks. The caller should pend the switch. */
static void delay_current_tcb(uint32_t ticks)
{
    g_rtos_tcb_current->state       = RTOS_STATE_DELAYED;
    g_rtos_tcb_current->delay_ticks = ticks;
    RTOS_TRACE_TASK_BLOCK(g_rtos_tcb_current, 0, ticks);
}

void rtos_delay(uint32_t ticks)
{
    if (ticks == RTOS_WAIT_FOREVER) {
        system_panic();
    }
    uint32_t key = rtos_crit_enter();
    rtos_require_running_task();
    rtos_require_can_block(key);
    if (ticks == 0U) {
        /* Yield: leave the CPU but stay ready, behind anyone already queued. */
        g_rtos_tcb_current->state = RTOS_STATE_READY;
        rtos_ready_fifo_push_back(g_rtos_tcb_current);
    } else {
        delay_current_tcb(ticks);
    }
    rtos_port_pend_switch();
    /* Sync to take PendSV before returning to the caller. */
    rtos_crit_exit_sync(key);
}

bool rtos_delay_until(uint32_t *last_wake, uint32_t period)
{
    if (last_wake == 0 || period == 0U || period == RTOS_WAIT_FOREVER) {
        system_panic();
    }
    uint32_t key = rtos_crit_enter();
    rtos_require_running_task();
    rtos_require_can_block(key);
    uint32_t elapsed = rtos_tick_count() - *last_wake;
    *last_wake += period;
    if (elapsed >= period) {
        /* The wake tick has already passed, so do not block. */
        RTOS_TRACE_DELAY_UNTIL(*last_wake, period, false);
        rtos_crit_exit(key);
        return false;
    }
    delay_current_tcb(period - elapsed);
    rtos_port_pend_switch();
    rtos_crit_exit_sync(key);
    RTOS_TRACE_LOCKED(RTOS_TRACE_DELAY_UNTIL(*last_wake, period, true));
    return true;
}

void rtos_yield(void)
{
    rtos_delay(0U);
}

/* True once rtos_start has set up the idle task. */
static bool idle_started(void)
{
    return s_idle_tcb.state != RTOS_STATE_INACTIVE;
}

size_t rtos_task_count(void)
{
    return (size_t)rtos_sched_task_count() + (idle_started() ? 1U : 0U);
}

bool rtos_task_info(size_t index, rtos_task_info_t *info)
{
    if (info == 0) {
        system_panic();
    }
    if (index >= rtos_task_count()) {
        return false;
    }
    const rtos_tcb_t *tcb;

    if (index < rtos_sched_task_count()) {
        const rtos_task_config_t *task = rtos_sched_task((uint8_t)index);
        tcb                            = task->tcb;
        info->name                     = task->name;
        info->stack_bytes              = task->stack_bytes;
    } else {
        tcb               = &s_idle_tcb;
        info->name        = "idle";
        info->stack_bytes = sizeof(s_idle_stack);
    }
    info->tcb = tcb;

    /* Enter crit to ensure the state is preserved while we are reading. */
    uint32_t key      = rtos_crit_enter();
    info->state       = (rtos_task_state_t)tcb->state;
    info->prio        = tcb->prio;
    info->run_prio    = tcb->run_prio;
    info->delay_ticks = tcb->delay_ticks;
    info->wait_list   = tcb->wait_head;
    rtos_crit_exit(key);

    info->stack_unused = rtos_task_stack_unused(tcb);
    return true;
}

const rtos_tcb_t *rtos_task_self(void)
{
    return g_rtos_tcb_current;
}

uint32_t rtos_task_stack_unused(const rtos_tcb_t *tcb)
{
    if (!rtos_tcb_active(tcb)) {
        system_panic();
    }
    /* Scan the whole range from stack low (guard excluded) up to SP. */
    const uint32_t *end   = tcb->sp;
    const uint32_t *first = tcb->stack_low + 1;
    const uint32_t *p     = first;

    while (p < end && *p == RTOS_STACK_FILL) {
        p++;
    }
    return (uint32_t)(p - first) * (uint32_t)sizeof(uint32_t);
}
