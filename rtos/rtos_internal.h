#ifndef RTOS_INTERNAL_H
#define RTOS_INTERNAL_H

/*
 * Portable scheduler internals. Not a consumer API.
 */

#include <stdint.h>

#include "rtos_task.h"

#define RTOS_REGISTRY_MAX (RTOS_TASK_MAX + 1U) /* user tasks plus idle */
#define RTOS_STACK_MIN_SIZE \
    72U /* frame + r4-r11 + guard word; 8-byte aligned */
#define RTOS_STACK_FILL 0xA5A5A5A5U

extern rtos_tcb_t *g_rtos_current;

/* Yield and wake: append. Same-priority FIFO. */
void rtos_ready_push(rtos_tcb_t *tcb);
void rtos_make_ready(rtos_tcb_t *tcb);
void rtos_wait_enqueue(rtos_tcb_t **head, rtos_tcb_t **tail, rtos_tcb_t *tcb);
rtos_tcb_t *rtos_wait_dequeue(rtos_tcb_t **head, rtos_tcb_t **tail);
void rtos_preempt_if_ready_higher(void);

rtos_tcb_t *rtos_sched_next(void);
void rtos_sched_tick(void);

void rtos_require_running_task(void);
/* Halts on a held mutex or nested crit. */
void rtos_require_can_block(uint32_t primask);
void rtos_budget_new_job(void);
uint8_t rtos_task_known(const rtos_tcb_t *tcb);
void rtos_task_register(rtos_tcb_t *tcb);
void rtos_mark_started(void);

#if defined(RTOS_HOST_TEST)
void rtos_host_reset(void);
void rtos_host_start(void);
void rtos_host_switch(void);
void rtos_host_clear_pend(void);
uint16_t rtos_ready_bitmap(void);
rtos_tcb_t *rtos_ready_head(uint8_t prio);
uint8_t rtos_started(void);
#endif

#endif /* RTOS_INTERNAL_H */
