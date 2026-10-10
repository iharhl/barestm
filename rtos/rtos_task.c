#include "rtos_task.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
#include "system.h"

#if defined(MALLOC_ENABLED) && (MALLOC_ENABLED)
#error "barestm::rtos_preempt cannot be linked with barestm::malloc"
#endif

static rtos_tcb_t s_idle_tcb;
/* 128 B: idle call frames + 64 B saved context + guard/alignment headroom. */
static uint32_t s_idle_stack[32] __attribute__((aligned(8)));

/* Task functions must not return. The initial PSP frame's LR points here. */
void rtos_task_exit(void)
{
    system_halt();
}

static void idle_fn(void *arg)
{
    (void)arg;
    for (;;) {
        rtos_port_idle();
    }
}

static void stack_fill(void *stack, uint32_t stack_bytes)
{
    uint32_t *p = (uint32_t *)stack;
    uint32_t n  = stack_bytes / 4U;
    uint32_t i;

    for (i = 0U; i < n; i++) {
        p[i] = RTOS_STACK_FILL;
    }
}

static uint8_t task_config_ok(const rtos_tcb_t *tcb,
                              void (*fn)(void *),
                              const void *stack,
                              uint32_t stack_bytes)
{
    /* Invalid pointers. */
    if (tcb == 0 || fn == 0 || stack == 0) {
        return 0U;
    }
    /* Stack size too small. */
    if (stack_bytes < RTOS_STACK_MIN_SIZE) {
        return 0U;
    }
    /* AAPCS: PSP frames are 8-byte aligned. */
    if ((((uintptr_t)stack) & 7U) != 0U) {
        return 0U;
    }
    if ((stack_bytes & 7U) != 0U) {
        return 0U;
    }
    /* Reuse of an already-initialized TCB would corrupt the ready FIFOs. */
    if (tcb->state != RTOS_STATE_INACTIVE) {
        return 0U;
    }
    return 1U;
}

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
#if RTOS_WDG
    tcb->wdg_period    = 0U;
    tcb->wdg_remaining = 0U;
#endif
    tcb->prio        = prio;
    tcb->run_prio    = prio;
    tcb->state       = RTOS_STATE_READY;
    tcb->wait_result = 0U;

    stack_fill(stack, stack_bytes);
    rtos_port_stack_init(tcb, fn, arg, stack, stack_bytes);
    rtos_ready_push(tcb);
}

void rtos_init(const rtos_task_config_t *tasks, size_t count)
{
    if (tasks == 0 || count == 0U || count > UINT8_MAX ||
        rtos_initialized() != 0U || rtos_port_in_isr() != 0U) {
        system_halt();
        return;
    }
    /* Validate the whole table before mutating any TCB or ready queue. */
    for (size_t i = 0U; i < count; i++) {
        const rtos_task_config_t *task = &tasks[i];
        if (task->prio > RTOS_PRIO_USER_LOWEST ||
            task_config_ok(task->tcb, task->fn, task->stack,
                           task->stack_bytes) == 0U) {
            system_halt();
            return;
        }
        for (size_t j = 0U; j < i; j++) {
            if (tasks[j].tcb == task->tcb) {
                system_halt();
                return;
            }
        }
    }
    rtos_sched_init(tasks, (uint8_t)count);
    for (size_t i = 0U; i < count; i++) {
        const rtos_task_config_t *task = &tasks[i];
        task_init(task->tcb, task->fn, task->arg, task->stack,
                  task->stack_bytes, task->prio);
    }
}

void rtos_start(void)
{
    if (rtos_initialized() == 0U || g_rtos_current != 0 ||
        rtos_port_in_isr() != 0U) {
        system_halt();
    }
    /*
     * Hold IRQs until SysTick and the first PendSV are armed. This lock is
     * never exited; rtos_port_start() unmasks with cpsie i.
     */
    (void)rtos_crit_enter();
    task_init(&s_idle_tcb, idle_fn, 0, s_idle_stack, sizeof(s_idle_stack),
              RTOS_PRIO_LOWEST);
    rtos_mark_started();
    /* No running task yet; PendSV skips the save and just pops the first. */
    g_rtos_current = 0;
    rtos_port_start();
}

void rtos_delay(uint32_t ticks)
{
    uint32_t key;

    key = rtos_crit_enter();
    rtos_require_running_task();
    /* Delay FOREVER: task has no wake path. */
    if (ticks == RTOS_WAIT_FOREVER) {
        system_halt();
#if defined(RTOS_HOST_TEST)
        rtos_crit_exit(key);
        return;
#endif
    }
    rtos_require_can_block(key);
    if (ticks == 0U) {
        /* Yield: leave the CPU but stay ready, behind anyone already queued. */
        g_rtos_current->state = RTOS_STATE_READY;
        rtos_ready_push(g_rtos_current);
    } else {
        g_rtos_current->state       = RTOS_STATE_DELAYED;
        g_rtos_current->delay_ticks = ticks;
    }
    rtos_port_pend_switch();
    rtos_crit_exit(key);
}

void rtos_yield(void)
{
    rtos_delay(0U);
}
