#ifndef RTOS_EVENT_H
#define RTOS_EVENT_H

/**
 * @file
 * @brief Per-task event flags: 32 bits in each TCB.
 *
 * Any task or ISR sets bits on a task, while only that task waits on them.
 *
 * Do not wait while holding a mutex or inside rtos_crit_enter.
 */

#include <stdint.h>

#include "rtos_task.h"

/**
 * @brief Wait for any bit in @p mask and clear the bits that matched.
 *
 * @param mask          Bits to wait for. A zero mask halts.
 * @param timeout_ticks Ticks to wait. 0 tries once, RTOS_WAIT_FOREVER waits
 *                      without a countdown.
 *
 * @return The matched bits, or 0 on timeout or a failed try.
 */
uint32_t rtos_event_wait(uint32_t mask, uint32_t timeout_ticks);

/**
 * @brief Set a task's event flags and wake it if it waits on any of them.
 *
 * @param tcb  A user task from rtos_init.
 * @param bits Bits to set.
 *
 * @note Callable from main, a task, or an ISR.
 */
void rtos_event_set(rtos_tcb_t *tcb, uint32_t bits);

#endif /* RTOS_EVENT_H */
