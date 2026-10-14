#ifndef WWDG_H
#define WWDG_H

#include <stdint.h>

typedef enum {
    WWDG_DIV_1 = 0,
    WWDG_DIV_2,
    WWDG_DIV_4,
    WWDG_DIV_8,
    WWDG_DIV_16,
    WWDG_DIV_32,
    WWDG_DIV_64,
    WWDG_DIV_128,
} wwdg_prescaler_t;

#define WWDG_COUNTER_MIN 0x40U
#define WWDG_COUNTER_MAX 0x7FU

/*
 * Start the window watchdog using the APB peripheral clock (PCLK).
 *
 * The WWDG is a 7-bit down-counter that decrements once per tick and resets
 * the MCU when it drops below 0x40. A feed is accepted only while
 * the counter is at or below window; feeding earlier also resets the MCU:
 *
 *   reload ... window+1 | window ... 0x40 | 0x3F
 *   feed -> reset       | feed OK         | reset
 *
 * prescaler: a WWDG_DIV_* supported by the device.
 * reload: 0x40..0x7F, counter start value (also written by each feed).
 * window: 0x40..0x7F, highest counter value at which feeding is allowed.
 *         window >= reload disables the "too early" limit.
 * ewi: 0 disables, 1 enables the early wakeup interrupt (EWI) at counter
 *         0x40, one tick before reset, and enables WWDG_IRQn in the NVIC.
 *         The interrupt calls wwdg_ewi_cb().
 *
 * Counter tick [sec] = 4096 * divider / PCLK_Hz. Measured from start/feed:
 *   earliest feed     = (reload - window) ticks (0 if window >= reload),
 *   latest feed / EWI = (reload - 0x40) ticks,
 *   reset             = (reload - 0x3F) ticks.
 * Example: reload 0x7F, window 0x60 -> feed between 31 and 63 ticks.
 *
 * Returns 1 on success, 0 for invalid input or an already running watchdog.
 */
int wwdg_start(wwdg_prescaler_t prescaler,
               uint32_t reload,
               uint32_t window,
               int ewi);

/*
 * Reload the running watchdog counter. reload must be 0x40..0x7F.
 * Feed when the current counter is between 0x40 and window (inclusive).
 * Feeding above window or letting the counter fall below 0x40 resets the MCU.
 * Returns 1 after writing, 0 for invalid reload without writing.
 */
int wwdg_feed(uint32_t reload);

/* Return 1 if the EWI flag (raised at counter 0x40) is set, else 0. */
int wwdg_ewi_pending(void);

/* Clear the EWI flag. */
void wwdg_clear_ewi(void);

/*
 * Called from the WWDG interrupt when ewi is enabled.
 *
 * The weak default feeds once, records the crash, then resets/halts.
 * Define a strong wwdg_ewi_cb() to replace it.
 *
 * No need to clear the EWI flag as WWDG ISR clears it. The WWDG resets one
 * tick after EWI - override should either contain an atomic / very fast
 * routine or the user might need to feed before manually resetting.
 *
 * EWI cannot fire while PRIMASK is set or a same/higher priority handler
 * is stuck; the WWDG then resets without a dump.
 */
void wwdg_ewi_cb(const uint32_t *frame, uint32_t exc_return);

/* Set watchdog behavior on debugger halt: nonzero pauses, zero keeps running. */
void wwdg_debug_freeze(int freeze);

#endif /* WWDG_H */
