#include "rtos_mutex.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
#include "system.h"

void rtos_mutex_init(rtos_mutex_t *mutex, uint8_t ceiling)
{
    if (mutex == 0) {
        system_halt();
        return;
    }
    if (ceiling > RTOS_PRIO_USER_LOWEST) {
        system_halt();
        return;
    }
    mutex->ceiling   = ceiling;
    mutex->owner     = 0;
    mutex->held_next = 0;
}

static void mutex_recompute_run_prio(rtos_tcb_t *tcb)
{
    const rtos_mutex_t *held;
    uint8_t prio = tcb->prio;

    held = tcb->held;
    while (held != 0) {
        if (held->ceiling < prio) {
            prio = held->ceiling;
        }
        held = held->held_next;
    }
    tcb->run_prio = prio;
}

static void mutex_take(rtos_mutex_t *mutex, rtos_tcb_t *tcb)
{
    mutex->owner     = tcb;
    mutex->held_next = tcb->held;
    tcb->held        = mutex;
    if (mutex->ceiling < tcb->run_prio) {
        tcb->run_prio = mutex->ceiling;
    }
}

static void mutex_drop(rtos_mutex_t *mutex, rtos_tcb_t *tcb)
{
    rtos_mutex_t *prev = 0;
    rtos_mutex_t *cur  = tcb->held;

    while (cur != 0) {
        if (cur == mutex) {
            if (prev == 0) {
                tcb->held = cur->held_next;
            } else {
                prev->held_next = cur->held_next;
            }
            break;
        }
        prev = cur;
        cur  = cur->held_next;
    }
    mutex->held_next = 0;
    mutex->owner     = 0;
    mutex_recompute_run_prio(tcb);
}

void rtos_mutex_lock(rtos_mutex_t *mutex)
{
    uint32_t key;

    if (mutex == 0) {
        system_halt();
    }
    key = rtos_crit_enter();
    rtos_require_task_context();
    if (g_rtos_current->prio < mutex->ceiling) {
        system_halt();
        rtos_crit_exit(key);
        return;
    }
    if (mutex->owner == g_rtos_current) {
        system_halt();
        rtos_crit_exit(key);
        return;
    }
    if (mutex->owner != 0) {
        system_halt();
        rtos_crit_exit(key);
        return;
    }
    mutex_take(mutex, g_rtos_current);
    rtos_crit_exit(key);
}

void rtos_mutex_unlock(rtos_mutex_t *mutex)
{
    uint32_t key;

    if (mutex == 0) {
        system_halt();
    }
    key = rtos_crit_enter();
    rtos_require_task_context();
    if (mutex->owner != g_rtos_current) {
        system_halt();
    }
    mutex_drop(mutex, g_rtos_current);
    rtos_preempt_if_ready_higher();
    rtos_crit_exit(key);
}
