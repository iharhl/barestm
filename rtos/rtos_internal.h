#ifndef RTOS_INTERNAL_H
#define RTOS_INTERNAL_H

/* Portable scheduler internals. Not meant for a consumer. */

#include <stdbool.h>
#include <stdint.h>

#include "cpu.h"
#include "rtos_crit.h"
#include "rtos_task.h"
#include "rtos_trace.h"

#define RTOS_STACK_FILL 0xA5A5A5A5U

extern rtos_tcb_t *g_rtos_tcb_current;

/*
 * Run an API hook under the kernel lock after a blocking wait, which returns
 * with IRQs unmasked.
 */
#ifdef RTOS_TRACE_ENABLED
#define RTOS_TRACE_LOCKED(hook)           \
    do {                                  \
        uint32_t key = rtos_crit_enter(); \
        hook;                             \
        rtos_crit_exit(key);              \
    } while (0)
#else
#define RTOS_TRACE_LOCKED(hook) ((void)0)
#endif

/*
 * Leave the kernel lock and flush the pipeline so a pended PendSV is taken
 * before the next instruction. Ends every blocking call (delay, yield, sem
 * take, event wait, queue send or receive).
 */
static ATTR_INLINE void rtos_crit_exit_sync(uint32_t primask)
{
    rtos_crit_exit(primask);
    cpu_isb();
}

/* Return true if TCB was set up by rtos_init or rtos_start. */
static ATTR_INLINE bool rtos_tcb_active(const rtos_tcb_t *tcb)
{
    return tcb != 0 && tcb->state != RTOS_STATE_INACTIVE;
}

/* Append tcb to the ready FIFO queue. */
void rtos_ready_fifo_push_back(rtos_tcb_t *tcb);

/*
 * End tcb's wait with success: set wait_result, make it READY, and pend a
 * switch if it preempts current.
 */
void rtos_wait_complete(rtos_tcb_t *tcb);

/* Insert tcb in a wait queue: by run_prio, FIFO within a prio. */
void rtos_wait_enqueue(rtos_tcb_t **head, rtos_tcb_t *tcb);

/* Unlink and return the queue head, or 0 if the queue is empty. */
rtos_tcb_t *rtos_wait_dequeue(rtos_tcb_t **head);

/*
 * Set current tcb as WAITING with wait_arg until a wake or timeout_ticks pass.
 * wait_head is the queue to wait on, or 0 for an event wait. Leaves the lock
 * taken as key and returns wait_result.
 */
bool rtos_block_current_tcb(rtos_tcb_t **wait_head,
                            uint32_t wait_arg,
                            uint32_t timeout_ticks,
                            uint32_t key);

/* Pend a switch if a ready task is more urgent than current. */
void rtos_preempt_if_more_urgent_ready(void);

/*
 * PendSV: requeue a preempted current, then make the next task current.
 * Returns the new current TCB.
 */
rtos_tcb_t *rtos_sched_next(void);

/* SysTick: count down watchdogs and timeouts, waking tasks that are due. */
void rtos_sched_tick(void);

/* Initial PSP LR. Returning from the task function lands here and halts. */
void rtos_task_exit(void) ATTR_NORETURN;

/* Halts unless the caller is the RUNNING task after start. */
void rtos_require_running_task(void);

/* Halts on a held mutex or nested crit. */
void rtos_require_can_block(uint32_t primask);

/* Register the task table. */
void rtos_sched_init(const rtos_task_config_t *tasks, uint8_t count);

/* Return true once rtos_init has registered the task table. */
bool rtos_initialized(void);

/* Number of entries in the registered task table, 0 before rtos_init. */
uint8_t rtos_sched_task_count(void);

/* Return the task table entry at index (must be below the count). */
const rtos_task_config_t *rtos_sched_task(uint8_t index);

#endif /* RTOS_INTERNAL_H */
