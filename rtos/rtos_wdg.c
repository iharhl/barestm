#include "rtos_wdg.h"
#include "crash_dump.h"
#include "rtos_crit.h"
#include "rtos_internal.h"
#include "system.h"

/* Nonzero for an initialized user task. Only rtos_init leaves a TCB
 * non-INACTIVE, and the idle TCB is private to rtos_task.c.
 */
static uint32_t wdg_tcb_valid(const rtos_tcb_t *tcb)
{
    return tcb != 0 && tcb->state != RTOS_STATE_INACTIVE;
}

void rtos_wdg_start(rtos_tcb_t *tcb, uint32_t ticks)
{
    uint32_t key = rtos_crit_enter();

    if (wdg_tcb_valid(tcb) == 0U || ticks == 0U) {
        system_panic();
    }
    tcb->wdg_period    = ticks;
    tcb->wdg_remaining = ticks;
    rtos_crit_exit(key);
}

void rtos_wdg_feed(void)
{
    uint32_t key = rtos_crit_enter();

    rtos_require_running_task();
    g_rtos_current->wdg_remaining = g_rtos_current->wdg_period;
    rtos_crit_exit(key);
}

void rtos_wdg_stop(rtos_tcb_t *tcb)
{
    uint32_t key = rtos_crit_enter();

    if (wdg_tcb_valid(tcb) == 0U) {
        system_panic();
    }
    tcb->wdg_period    = 0U;
    tcb->wdg_remaining = 0U;
    rtos_crit_exit(key);
}

ATTR_WEAK void rtos_wdg_expired_cb(const rtos_tcb_t *tcb)
{
    /* Records SysTick-context registers and PSP. */
    crash_dump_capture(CRASH_FAULT_RTOS_WDG, (uint32_t)(uintptr_t)tcb);
}
