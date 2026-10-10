#include "rtos_wdg.h"
#include "crash_dump.h"
#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
#include "system.h"

static uint32_t wdg_tcb_valid(const rtos_tcb_t *tcb)
{
    return tcb != 0 && rtos_initialized() != 0U &&
           tcb->state != RTOS_STATE_INACTIVE &&
           tcb->prio <= RTOS_PRIO_USER_LOWEST;
}

void rtos_wdg_start(rtos_tcb_t *tcb, uint32_t ticks)
{
    uint32_t key = rtos_crit_enter();

    if (wdg_tcb_valid(tcb) == 0U || ticks == 0U) {
        system_halt();
        rtos_crit_exit(key);
        return;
    }
    tcb->wdg_period    = ticks;
    tcb->wdg_remaining = ticks;
    rtos_crit_exit(key);
}

void rtos_wdg_feed(void)
{
    uint32_t key = rtos_crit_enter();

    if (g_rtos_current == 0 || rtos_port_in_isr() != 0U ||
        g_rtos_current->state != RTOS_STATE_RUNNING) {
        system_halt();
        rtos_crit_exit(key);
        return;
    }
    g_rtos_current->wdg_remaining = g_rtos_current->wdg_period;
    rtos_crit_exit(key);
}

void rtos_wdg_stop(rtos_tcb_t *tcb)
{
    uint32_t key = rtos_crit_enter();

    if (wdg_tcb_valid(tcb) == 0U) {
        system_halt();
        rtos_crit_exit(key);
        return;
    }
    tcb->wdg_period    = 0U;
    tcb->wdg_remaining = 0U;
    rtos_crit_exit(key);
}

void __attribute__((weak)) rtos_wdg_expired(const rtos_tcb_t *tcb)
{
    /* A software watchdog report has no captured register frame. */
    crash_dump_capture(0, 0U, CRASH_FAULT_WDG, (uint32_t)(uintptr_t)tcb, 0);
}
