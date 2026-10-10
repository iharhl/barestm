#include "rtos_mutex.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "system.h"

void rtos_mutex_init(rtos_mutex_t *mutex, uint8_t ceiling)
{
    if (mutex == 0) {
        system_halt();
        return;
    }
    /* Ceiling is 0-14. Idle never locks, so 15 is not a legal ceiling. */
    if (ceiling > RTOS_PRIO_USER_LOWEST) {
        system_halt();
        return;
    }
    mutex->ceiling   = ceiling;
    mutex->owner     = 0;
    mutex->held_next = 0;
}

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
        system_halt();
        return;
    }
    key = rtos_crit_enter();
    rtos_require_running_task();
    /*
     * Check two halt conditions (ceiling or config bug):
     * 1) Legal lock is a free mutex whose ceiling is at least as urgent
     *    as this task's base prio, so if prio < ceiling - this task
     *    is too urgent.
     * 2) Busy mutex is a double-lock or a contender that ran while the
     *    holder still owned it.
     */
    if (g_rtos_current->prio < mutex->ceiling || mutex->owner != 0) {
        system_halt();
#if defined(RTOS_HOST_TEST)
        rtos_crit_exit(key);
        return;
#endif
    }
    mutex_take(mutex, g_rtos_current);
    rtos_crit_exit(key);
}

void rtos_mutex_unlock(rtos_mutex_t *mutex)
{
    uint32_t key;

    if (mutex == 0) {
        system_halt();
        return;
    }
    key = rtos_crit_enter();
    rtos_require_running_task();
    if (mutex->owner != g_rtos_current || g_rtos_current->held != mutex) {
        system_halt();
#if defined(RTOS_HOST_TEST)
        rtos_crit_exit(key);
        return;
#endif
    }
    mutex_drop(mutex, g_rtos_current);
    /* run_prio may have dropped; a ready task can now be more urgent. */
    rtos_preempt_if_ready_higher();
    rtos_crit_exit(key);
}
