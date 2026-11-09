#ifndef RTOS_WDG_H
#define RTOS_WDG_H

#include "rtos_task.h"

#ifdef RTOS_WDG_ENABLED
/* Arm or re-arm a per-task software watchdog.
 *
 * tcb must be an initialized user task.
 * ticks is the reload period. Starting an armed watchdog replaces its period
 * and reloads the countdown.
 * 
 * A watchdog may be started from main after init; counting begins with SysTick.
 */
void rtos_wdg_start(rtos_tcb_t *tcb, uint32_t ticks);

/* Reload the running task's countdown to its period.
 * Feeding an unarmed watchdog is a no-op.
 */
void rtos_wdg_feed(void);

/* Disarm a task's watchdog. If unarmed - no-op. */
void rtos_wdg_stop(rtos_tcb_t *tcb);

/* Expiry callback. The weak default captures the crash dump and halts.
 * Define a strong one to replace it. Called from SysTick with normal
 * interrupts masked.
 */
void rtos_wdg_expired_cb(const rtos_tcb_t *tcb) ATTR_NORETURN;
#endif

#endif /* RTOS_WDG_H */
