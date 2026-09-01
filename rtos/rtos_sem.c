#include "rtos_sem.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
#include "system.h"

void rtos_sem_init(rtos_sem_t *sem, uint32_t initial)
{
    if (sem == 0) {
        system_halt();
        return;
    }
    sem->count     = initial;
    sem->wait_head = 0;
    sem->wait_tail = 0;
}

/* Wake the oldest waiter, or bump the count if nobody is waiting. */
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
        return 0;
    }
    key = rtos_crit_enter();
    rtos_require_running_task();
    if (sem->count > 0U) {
        sem->count--;
        rtos_budget_new_job();
        rtos_crit_exit(key);
        return 1;
    }
    if (timeout_ticks == 0U) {
        /* Failed try-once returns immediately. That is not a wait. */
        rtos_crit_exit(key);
        return 0;
    }
    /*
     * Waiting with a mutex held can deadlock: the other task may need
     * that mutex before it can give this semaphore.
     */
    if (g_rtos_current->held != 0) {
        system_halt();
        rtos_crit_exit(key);
        return 0;
    }
    /*
     * take must switch. If an outer rtos_crit_enter still has IRQs
     * masked, restoring that PRIMASK would return before PendSV.
     */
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
    /* ISB: PendSV writes wait_result; read it only after the switch. */
    rtos_crit_exit_sync(key);
    got = (int)g_rtos_current->wait_result;
    return got;
}

void rtos_sem_give(rtos_sem_t *sem)
{
    uint32_t key;

    if (sem == 0) {
        system_halt();
        return;
    }
    key = rtos_crit_enter();
    rtos_require_running_task();
    sem_wake_or_count(sem);
    rtos_crit_exit(key);
}

void rtos_sem_give_from_isr(rtos_sem_t *sem)
{
    uint32_t key;

    if (sem == 0) {
        system_halt();
        return;
    }
    if (rtos_port_in_isr() == 0U) {
        /* Thread code must use rtos_sem_give. Mixing the two paths is a bug. */
        system_halt();
        return;
    }
    key = rtos_crit_enter();
    sem_wake_or_count(sem);
    rtos_crit_exit(key);
}
