#include "rtos_mutex.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "system.h"

void rtos_mutex_init(rtos_mutex_t *mutex, uint8_t ceiling)
{
    if (mutex == 0) {
        system_panic();
    }
    /* Ceiling is 0-14. Idle never locks, so 15 is not a legal ceiling. */
    if (ceiling > RTOS_PRIO_USER_LOWEST) {
        system_panic();
    }
    mutex->ceiling   = ceiling;
    mutex->owner     = 0;
    mutex->held_next = 0;
}

/* Make tcb the owner, push on its held stack, and boost to the ceiling. */
static void mutex_take(rtos_mutex_t *mutex, rtos_tcb_t *tcb)
{
    mutex->saved_prio = tcb->run_prio;
    mutex->owner      = tcb;
    mutex->held_next  = tcb->held;
    tcb->held         = mutex;
    /* Immediate ceiling: boost before anyone waits. */
    if (mutex->ceiling < tcb->run_prio) {
        tcb->run_prio = mutex->ceiling;
    }
}

/* Clear the owner, pop from tcb's held stack, and restore its run_prio. */
static void mutex_drop(rtos_mutex_t *mutex, rtos_tcb_t *tcb)
{
    tcb->held        = mutex->held_next;
    tcb->run_prio    = mutex->saved_prio;
    mutex->held_next = 0;
    mutex->owner     = 0;
}

void rtos_mutex_lock(rtos_mutex_t *mutex)
{
    uint32_t key;

    if (mutex == 0) {
        system_panic();
    }
    key = rtos_crit_enter();
    rtos_require_running_task();
    /*
     * Check two halt conditions:
     * 1) Prio of the task is lower than the ceiling - this task
     *    is too urgent.
     * 2) Double-lock or another condender took the mutex.
     */
    if (g_rtos_current->prio < mutex->ceiling || mutex->owner != 0) {
        system_panic();
    }
    mutex_take(mutex, g_rtos_current);
    RTOS_TRACE_MUTEX_LOCK(mutex);
    rtos_crit_exit(key);
}

void rtos_mutex_unlock(rtos_mutex_t *mutex)
{
    uint32_t key;

    if (mutex == 0) {
        system_panic();
    }
    key = rtos_crit_enter();
    rtos_require_running_task();
    /* Verify the task that unlocks owns the mutex. */
    if (mutex->owner != g_rtos_current || g_rtos_current->held != mutex) {
        system_panic();
    }
    mutex_drop(mutex, g_rtos_current);
    /* run_prio may have dropped; a ready task can now be more urgent. */
    rtos_preempt_if_ready_higher();
    RTOS_TRACE_MUTEX_UNLOCK(mutex);
    rtos_crit_exit(key);
}
