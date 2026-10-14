#ifndef RTOS_WDG_H
#define RTOS_WDG_H

#include "rtos_task.h"

#ifdef RTOS_WDG_ENABLED
/* Arm or re-arm a per-task software watchdog. Task or ISR context, after init.
 * tcb must be an initialized user task registered with rtos_init().
 * ticks is the reload period; zero halts. Starting an armed watchdog replaces
 * its period and reloads the countdown. Every nonzero uint32_t period is
 * finite, including UINT32_MAX (no FOREVER sentinel here).
 * Tasks without a started watchdog are unmonitored. A watchdog may be started
 * from main after init; counting begins with SysTick.
 */
void rtos_wdg_start(rtos_tcb_t *tcb, uint32_t ticks);

/* Reload the running task's countdown to its period. Task context only;
 * feeding an unarmed watchdog is a no-op.
 */
void rtos_wdg_feed(void);

/* Disarm tcb's watchdog. Task or ISR context; unarmed is a no-op. */
void rtos_wdg_stop(rtos_tcb_t *tcb);

/* Expiry callback. The weak default captures the crash dump and halts/resets.
 * Define a strong one to replace it. Called from SysTick with normal
 * interrupts masked.
 */
void rtos_wdg_expired_cb(const rtos_tcb_t *tcb) ATTR_NORETURN;
#endif

#endif /* RTOS_WDG_H */
