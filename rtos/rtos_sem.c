#include "rtos_sem.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
#include "system.h"

void rtos_sem_init(rtos_sem_t *sem, uint32_t initial)
{
    if (sem == 0) {
        system_halt();
    }
    sem->count     = initial;
    sem->wait_head = 0;
    sem->wait_tail = 0;
}

static void sem_wake_or_count(rtos_sem_t *sem)
{
    rtos_tcb_t *waiter;

    waiter = rtos_wait_dequeue(&sem->wait_head, &sem->wait_tail);
    if (waiter == 0) {
        if (sem->count != UINT32_MAX) {
            sem->count++;
        }
        return;
    }
    waiter->wait_result = 1U;
    rtos_make_ready(waiter);
}

int rtos_sem_take(rtos_sem_t *sem, uint32_t timeout_ticks)
{
    uint32_t key;
    int got;

    if (sem == 0) {
        system_halt();
    }
    key = rtos_crit_enter();
    rtos_require_task_context();
    if (sem->count > 0U) {
        sem->count--;
        rtos_budget_new_job();
        rtos_crit_exit(key);
        return 1;
    }
    if (timeout_ticks == 0U) {
        rtos_crit_exit(key);
        return 0;
    }
    if (g_rtos_current->held != 0) {
        system_halt();
        rtos_crit_exit(key);
        return 0;
    }
    rtos_require_switch_unmasked(key);
    if (key != 0U) {
        rtos_crit_exit(key);
        return 0;
    }
    rtos_budget_new_job();
    g_rtos_current->wait_result = 0U;
    g_rtos_current->state       = RTOS_ST_WAITING;
    g_rtos_current->delay_ticks = timeout_ticks;
    rtos_wait_enqueue(&sem->wait_head, &sem->wait_tail, g_rtos_current);
    rtos_port_pend_switch();
    rtos_crit_exit_sync(key);
    got = (int)g_rtos_current->wait_result;
    return got;
}

void rtos_sem_give(rtos_sem_t *sem)
{
    uint32_t key;

    if (sem == 0) {
        system_halt();
    }
    key = rtos_crit_enter();
    rtos_require_task_context();
    sem_wake_or_count(sem);
    rtos_crit_exit(key);
}

void rtos_sem_give_from_isr(rtos_sem_t *sem)
{
    uint32_t key;

    if (sem == 0) {
        system_halt();
    }
    if (rtos_port_in_isr() == 0U) {
        system_halt();
    }
    key = rtos_crit_enter();
    sem_wake_or_count(sem);
    rtos_crit_exit(key);
}
