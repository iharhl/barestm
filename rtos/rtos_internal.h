#ifndef RTOS_INTERNAL_H
#define RTOS_INTERNAL_H

/*
 * Portable scheduler internals. Not meant for a consumer.
 */

#include <stdbool.h>
#include <stdint.h>

#include "rtos_task.h"

#define RTOS_STACK_MIN_SIZE \
    72U /* frame + r4-r11 + guard word; 8-byte aligned */
#define RTOS_STACK_FILL 0xA5A5A5A5U

extern rtos_tcb_t *g_rtos_current;

/* Append tcb to the ready FIFO queue. */
void rtos_ready_push(rtos_tcb_t *tcb);

/* Wake tcb into and put it in ready FIFO. Pends a switch if it preempts current. */
void rtos_make_ready(rtos_tcb_t *tcb);

/* Insert tcb in a wait queue: by run_prio, FIFO within a prio. */
void rtos_wait_enqueue(rtos_tcb_t **head, rtos_tcb_t *tcb);

/* Unlink and return the queue head, or 0 if the queue is empty. */
rtos_tcb_t *rtos_wait_dequeue(rtos_tcb_t **head);

/* Pend a switch if a ready task is more urgent than current. */
void rtos_preempt_if_ready_higher(void);

/* PendSV: requeue a preempted current, then make the next task current.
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

#endif /* RTOS_INTERNAL_H */
