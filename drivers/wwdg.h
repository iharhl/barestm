#ifndef WWDG_H
#define WWDG_H

#include <stdbool.h>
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
/* Reload the EWI handler writes before wwdg_ewi_cb(). */
#define WWDG_EWI_FEED    0x50U
/* aux of an early-warning crash record. */
#define WWDG_CRASH_EWI   1U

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
 * ewi: true enables the early wakeup interrupt (EWI) at counter
 *         0x40, one tick before reset, and enables WWDG_IRQn in the NVIC.
 *         The driver's WWDG interrupt handler calls wwdg_ewi_cb().
 *
 * Counter tick [sec] = 4096 * divider / PCLK_Hz. Measured from start/feed:
 *   earliest feed     = (reload - window) ticks (0 if window >= reload),
 *   latest feed / EWI = (reload - 0x40) ticks,
 *   reset             = (reload - 0x3F) ticks.
 * Example: reload 0x7F, window 0x60 -> feed between 31 and 63 ticks.
 *
 * Returns true on success, false for invalid input or an already running watchdog.
 */
bool wwdg_start(wwdg_prescaler_t prescaler,
                uint32_t reload,
                uint32_t window,
                bool ewi);

/*
 * Reload the running watchdog counter. reload must be 0x40..0x7F.
 * Feed when the current counter is between 0x40 and window (inclusive).
 * Feeding above window or letting the counter fall below 0x40 resets the MCU.
 * Returns true after writing, false for invalid reload without writing.
 */
bool wwdg_feed(uint32_t reload);

/* Return true if the EWI flag (raised at counter 0x40) is set. */
bool wwdg_ewi_pending(void);

/* Clear the EWI flag. */
void wwdg_clear_ewi(void);

/*
 * Optional hook, called from the WWDG interrupt when ewi is enabled.
 *
 * Before the call the driver's handler clears the EWI flag and feeds once,
 * so the hook and a crash capture get (WWDG_EWI_FEED - 0x3F) ticks before
 * reset.
 *
 * The driver defines isr_wwdg, so an application cannot also define it.
 * Instead, define a strong wwdg_ewi_cb().
 *
 * Return false to treat the early warning as a crash. The handler records a
 * crash dump and halts the CPU until the WWDG resets the MCU. Peripherals
 * keep their last state while the CPU is halted, so switch off actuators
 * here before returning. The weak default returns false.
 *
 * Return true to ignore the warning and resume the interrupted code,
 * which must then keep feeding as usual. Only resume when
 * window >= WWDG_EWI_FEED. The handler's feed restarts the counter at
 * WWDG_EWI_FEED. With a lower window, the counter starts above it, so the
 * next regular feed can come too early and reset the MCU.
 *
 * EWI cannot fire while PRIMASK is set or a same/higher priority handler is
 * stuck; the WWDG then resets without a dump.
 */
bool wwdg_ewi_cb(void);

/*
 * Internal: body of the driver's isr_wwdg. Clears EWIF, feeds once with
 * WWDG_EWI_FEED, then calls wwdg_ewi_cb(). Returns 0 to resume, or
 * WWDG_CRASH_EWI to record a crash. Not for application use.
 */
uint32_t wwdg_ewi_service(void);

/* Set watchdog behavior on debugger halt: true pauses, false keeps running. */
void wwdg_debug_freeze(bool freeze);

#endif /* WWDG_H */
