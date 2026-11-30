#ifndef WWDG_H
#define WWDG_H

/**
 * @file
 * @brief Window watchdog (WWDG) driver.
 */

#include <stdbool.h>
#include <stdint.h>

/** @brief PCLK divider for the WWDG counter tick. */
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
/** @brief Reload the EWI handler writes before wwdg_ewi_cb(). */
#define WWDG_EWI_FEED    0x50U
/** @brief aux of an early-warning crash record. */
#define WWDG_CRASH_EWI   1U

/**
 * @brief Start the window watchdog using the APB peripheral clock (PCLK).
 *
 * The WWDG is a 7-bit down-counter that decrements once per tick and resets
 * the MCU when it drops below 0x40. A feed is accepted only while
 * the counter is at or below window; feeding earlier also resets the MCU:
 *
 *   reload ... window+1 | window ... 0x40 | 0x3F
 *   feed -> reset       | feed OK         | reset
 *
 * Counter tick [sec] = 4096 * divider / PCLK_Hz. Measured from start/feed:
 *   earliest feed     = (reload - window) ticks (0 if window >= reload),
 *   latest feed / EWI = (reload - 0x40) ticks,
 *   reset             = (reload - 0x3F) ticks.
 * Example: reload 0x7F, window 0x60 -> feed between 31 and 63 ticks.
 *
 * @param prescaler A WWDG_DIV_* supported by the device.
 * @param reload    0x40..0x7F, counter start value (also written by each
 *                  feed).
 * @param window    0x40..0x7F, highest counter value at which feeding is
 *                  allowed. window >= reload disables the "too early" limit.
 * @param ewi       true enables the early wakeup interrupt (EWI) at counter
 *                  0x40, one tick before reset, and enables WWDG_IRQn in the
 *                  NVIC. The driver's WWDG interrupt handler calls
 *                  wwdg_ewi_cb().
 *
 * @retval true  Started.
 * @retval false Invalid input, or the watchdog is already running.
 */
bool wwdg_start(wwdg_prescaler_t prescaler,
                uint32_t reload,
                uint32_t window,
                bool ewi);

/**
 * @brief Reload the running watchdog counter.
 *
 * Feed when the current counter is between 0x40 and window (inclusive).
 * Feeding above window or letting the counter fall below 0x40 resets the MCU.
 *
 * @param reload 0x40..0x7F.
 *
 * @retval true  Written.
 * @retval false Invalid @p reload; nothing written.
 */
bool wwdg_feed(uint32_t reload);

/** @brief Return true if the EWI flag (raised at counter 0x40) is set. */
bool wwdg_ewi_pending(void);

/** @brief Clear the EWI flag. */
void wwdg_clear_ewi(void);

/**
 * @brief Optional hook, called from the WWDG interrupt when ewi is enabled.
 *
 * Before the call the driver's handler clears the EWI flag and feeds once,
 * so the hook and a crash capture get (WWDG_EWI_FEED - 0x3F) ticks before
 * reset.
 *
 * The driver defines isr_wwdg, so an application cannot also define it.
 * Instead, define a strong wwdg_ewi_cb().
 *
 * EWI cannot fire while PRIMASK is set or a same/higher priority handler is
 * stuck; the WWDG then resets without a dump.
 *
 * @retval false Treat the early warning as a crash. The handler records a
 *               crash dump and halts the CPU until the WWDG resets the MCU.
 *               Peripherals keep their last state while the CPU is halted, so
 *               switch off actuators here before returning. The weak default
 *               returns false.
 * @retval true  Ignore the warning and resume the interrupted code, which must
 *               then keep feeding as usual. Only resume when
 *               window >= WWDG_EWI_FEED. The handler's feed restarts the
 *               counter at WWDG_EWI_FEED. With a lower window, the counter
 *               starts above it, so the next regular feed can come too early
 *               and reset the MCU.
 */
bool wwdg_ewi_cb(void);

/**
 * @brief Set watchdog behavior on debugger halt.
 *
 * @param freeze true pauses, false keeps running.
 */
void wwdg_debug_freeze(bool freeze);

#endif /* WWDG_H */
