#include "rtos_event.h"

#include "rtos_crit.h"
#include "rtos_internal.h"
#include "rtos_port.h"
#include "system.h"

/*
 * OR bits into tcb's flags. If tcb waits on any of them, clear the matched
 * bits, hand them over in wait_arg, and wake it.
 */
static void event_set(rtos_tcb_t *tcb, uint32_t bits)
{
    if (tcb == 0 || tcb->state == RTOS_STATE_INACTIVE) {
        system_panic();
    }
    tcb->event_bits |= bits;
    /* An event waiter is WAITING with no wait_head. */
    if (tcb->state != RTOS_STATE_WAITING || tcb->wait_head != 0) {
        return;
    }
    uint32_t matched = tcb->event_bits & tcb->wait_arg;
    if (matched == 0U) {
        return;
    }
    /*
     * Cleared here, not after the task runs, so a repeat set before then stays
     * pending.
     */
    tcb->event_bits &= ~matched;
    tcb->wait_arg    = matched;
    tcb->wait_result = true;
    rtos_make_ready(tcb);
}

uint32_t rtos_event_wait(uint32_t mask, uint32_t timeout_ticks)
{
    if (mask == 0U) {
        system_panic();
    }
    uint32_t key = rtos_crit_enter();
    rtos_require_running_task();
    rtos_tcb_t *cur  = g_rtos_current;
    uint32_t matched = cur->event_bits & mask;
    if (matched != 0U || timeout_ticks == 0U) {
        /* No wait, so a held mutex or nested crit is fine. */
        cur->event_bits &= ~matched;
        RTOS_TRACE_EVENT_WAIT(mask, timeout_ticks, matched);
        rtos_crit_exit(key);
        return matched;
    }
    rtos_require_can_block(key);
    cur->state       = RTOS_STATE_WAITING;
    cur->delay_ticks = timeout_ticks;
    cur->wait_arg    = mask;
    RTOS_TRACE_TASK_BLOCK(cur, 0, timeout_ticks);
    rtos_port_pend_switch();
    /*
     * Sync to take PendSV before reading the result. A set or timeout writes
     * it while this task is switched out.
     */
    rtos_crit_exit_sync(key);
    matched = cur->wait_result ? cur->wait_arg : 0U;
    RTOS_TRACE_LOCKED(RTOS_TRACE_EVENT_WAIT(mask, timeout_ticks, matched));
    return matched;
}

void rtos_event_set(rtos_tcb_t *tcb, uint32_t bits)
{
    uint32_t key = rtos_crit_enter();
    event_set(tcb, bits);
    RTOS_TRACE_EVENT_SET(tcb, bits);
    rtos_crit_exit(key);
}
