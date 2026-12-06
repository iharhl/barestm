#include "rtos_sem.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "system.h"

void rtos_sem_init(rtos_sem_t *sem, uint32_t initial)
{
    if (sem == 0) {
        system_panic();
    }
    sem->count     = initial;
    sem->wait_head = 0;
}

/* Wake the first queued waiter, or bump the count if nobody is waiting. */
static void sem_wake_or_count(rtos_sem_t *sem)
{
    rtos_tcb_t *waiter = rtos_wait_dequeue(&sem->wait_head);
    if (waiter == 0) {
        if (sem->count != UINT32_MAX) {
            sem->count++;
        }
        return;
    }
    rtos_wait_complete(waiter);
}

bool rtos_sem_take(rtos_sem_t *sem, uint32_t timeout_ticks)
{
    if (sem == 0) {
        system_panic();
    }
    uint32_t key = rtos_crit_enter();
    rtos_require_running_task();
    if (sem->count > 0U) {
        sem->count--;
        RTOS_TRACE_SEM_TAKE(sem, timeout_ticks, true);
        rtos_crit_exit(key);
        return true;
    }
    if (timeout_ticks == 0U) {
        /* Try-once does not wait, so a held mutex or nested crit is fine. */
        RTOS_TRACE_SEM_TAKE(sem, timeout_ticks, false);
        rtos_crit_exit(key);
        return false;
    }
    const bool taken =
        rtos_block_current_tcb(&sem->wait_head, 0U, timeout_ticks, key);
    RTOS_TRACE_LOCKED(RTOS_TRACE_SEM_TAKE(sem, timeout_ticks, taken));
    return taken;
}

void rtos_sem_give(rtos_sem_t *sem)
{
    if (sem == 0) {
        system_panic();
    }
    uint32_t key = rtos_crit_enter();
    sem_wake_or_count(sem);
    RTOS_TRACE_SEM_GIVE(sem);
    rtos_crit_exit(key);
}
