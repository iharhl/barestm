#ifndef RTOS_EVENT_H
#define RTOS_EVENT_H

/*
 * Per-task event flags: 32 bits in each TCB. Any task or ISR sets bits on a
 * task, while only that task waits on them.
 *
 * Do not wait while holding a mutex or inside rtos_crit_enter.
 */

#include <stdint.h>

#include "rtos_task.h"

/* Wait for any bit in mask, up to timeout_ticks. Timeout of 0 tries once,
 * RTOS_WAIT_FOREVER waits without a countdown. A zero mask halts.
 *
 * Returns the matched bits and clears them, or 0 on timeout or a failed try.
 */
uint32_t rtos_event_wait(uint32_t mask, uint32_t timeout_ticks);

/* Set tcb's event flags and wake it if it waits on any of them.
 * tcb must be a user task from rtos_init. Callable from main, a task, or an
 * ISR.
 */
void rtos_event_set(rtos_tcb_t *tcb, uint32_t bits);

#endif /* RTOS_EVENT_H */
