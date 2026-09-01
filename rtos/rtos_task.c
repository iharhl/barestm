#include "rtos_task.h"

#include <stddef.h>

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
#include "system.h"

#if defined(BAREST_HAS_MALLOC) && (BAREST_HAS_MALLOC)
#error "barestm::rtos_preempt cannot be linked with barestm::malloc"
#endif

static rtos_tcb_t s_idle_tcb;
static uint32_t s_idle_stack[64] __attribute__((aligned(8)));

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

static void task_init(rtos_tcb_t *tcb,
                      void (*fn)(void *),
                      void *arg,
                      void *stack,
                      uint32_t stack_bytes,
                      uint8_t prio,
                      uint32_t budget_ticks,
                      uint8_t user)
{
    if (tcb == 0 || fn == 0 || stack == 0) {
        system_halt();
        return;
    }
    if (prio >= RTOS_PRIO_COUNT) {
        system_halt();
        return;
    }
    /* 15 is the internal idle task. A user task at 15 could never preempt it. */
    if (user != 0U && prio > RTOS_PRIO_USER_LOWEST) {
        system_halt();
        return;
    }
    /* Stack size too small. */
    if (stack_bytes < RTOS_STACK_MIN) {
        system_halt();
        return;
    }
    /* AAPCS: PSP frames are 8-byte aligned. */
    if ((((uintptr_t)stack) & 7U) != 0U) {
        system_halt();
        return;
    }
    if ((stack_bytes & 7U) != 0U) {
        system_halt();
        return;
    }
    /* Reuse of an already-registered TCB would corrupt the ready FIFOs. */
    if (tcb->state != RTOS_ST_INACTIVE || rtos_task_known(tcb) != 0U) {
        system_halt();
        return;
    }

    tcb->stack_low    = (uint32_t *)stack;
    tcb->next         = 0;
    tcb->wait_next    = 0;
    tcb->wait_head    = 0;
    tcb->wait_tail    = 0;
    tcb->held         = 0;
    tcb->delay_ticks  = 0U;
    tcb->budget_ticks = budget_ticks;
    tcb->used_ticks   = 0U;
    tcb->prio         = prio;
    tcb->run_prio     = prio;
    tcb->state        = RTOS_ST_READY;
    tcb->wait_result  = 0U;

    stack_fill(stack, stack_bytes);
    rtos_port_stack_init(tcb, fn, arg, stack, stack_bytes);
    rtos_task_register(tcb, user);
    rtos_ready_push(tcb);
}

void rtos_task_create(rtos_tcb_t *tcb,
                      void (*fn)(void *),
                      void *arg,
                      void *stack,
                      uint32_t stack_bytes,
                      uint8_t prio,
                      uint32_t budget_ticks)
{
    task_init(tcb, fn, arg, stack, stack_bytes, prio, budget_ticks, 1U);
}

void rtos_start(void)
{
    /*
     * Hold IRQs until SysTick and the first PendSV are armed. This lock is
     * never exited; rtos_port_start() unmasks with cpsie i.
     */
    (void)rtos_crit_enter();
    task_init(&s_idle_tcb, idle_fn, 0, s_idle_stack, sizeof(s_idle_stack),
              RTOS_PRIO_LOWEST, 0U, 0U);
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
    /*
     * Delay while holding a mutex: the owner is asleep, the ceiling does
     * not run, and everyone else who needs the lock is stuck.
     */
    if (g_rtos_current->held != 0) {
        system_halt();
        rtos_crit_exit(key);
        return;
    }
    /* Delay FOREVER - task has no wake path. */
    if (ticks == RTOS_WAIT_FOREVER) {
        system_halt();
        rtos_crit_exit(key);
        return;
    }
    /*
     * Delay must take PendSV. If an outer rtos_crit_enter still has IRQs
     * masked, restoring that PRIMASK would return before the switch.
     */
    rtos_require_switch_unmasked(key);
    if (key != 0U) {
        rtos_crit_exit(key);
        return;
    }
    if (ticks == 0U) {
        /* Yield: leave the CPU but stay ready, behind anyone already queued. */
        g_rtos_current->state = RTOS_ST_READY;
        rtos_ready_push(g_rtos_current);
    } else {
        rtos_budget_new_job();
        g_rtos_current->state       = RTOS_ST_DELAYED;
        g_rtos_current->delay_ticks = ticks;
    }
    rtos_port_pend_switch();
    rtos_crit_exit(key);
}

void rtos_yield(void)
{
    rtos_delay(0U);
}
