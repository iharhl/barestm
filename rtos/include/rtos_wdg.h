#ifndef RTOS_WDG_H
#define RTOS_WDG_H

/**
 * @file
 * @brief Per-task software watchdog, built with RTOS_WDG_ENABLED.
 */

#include "rtos_task.h"

#ifdef RTOS_WDG_ENABLED
/**
 * @brief Arm or re-arm a per-task software watchdog.
 *
 * Starting an armed watchdog replaces its period and reloads the countdown.
 *
 * @param tcb   An initialized user task.
 * @param ticks Reload period.
 *
 * @note May be started from main after init; counting begins with SysTick.
 */
void rtos_wdg_start(rtos_tcb_t *tcb, uint32_t ticks);

/**
 * @brief Reload the running task's countdown to its period.
 *
 * Feeding an unarmed watchdog is a no-op.
 */
void rtos_wdg_feed(void);

/**
 * @brief Disarm a task's watchdog. If unarmed - no-op.
 *
 * @param tcb Task whose watchdog to disarm.
 */
void rtos_wdg_stop(rtos_tcb_t *tcb);

/**
 * @brief Expiry callback. The weak default captures the crash dump and halts.
 *
 * Define a strong one to replace it.
 *
 * @param tcb Task whose watchdog expired.
 *
 * @note Called from SysTick with normal interrupts masked.
 */
void rtos_wdg_expired_cb(const rtos_tcb_t *tcb) ATTR_NORETURN;
#endif

#endif /* RTOS_WDG_H */
