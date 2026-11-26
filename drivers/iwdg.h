#ifndef IWDG_H
#define IWDG_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    IWDG_DIV_4 = 0,
    IWDG_DIV_8,
    IWDG_DIV_16,
    IWDG_DIV_32,
    IWDG_DIV_64,
    IWDG_DIV_128,
    IWDG_DIV_256,
} iwdg_prescaler_t;

#define IWDG_RELOAD_MAX 0xFFFU

/*
 * Start the independent watchdog that uses the LSI oscillator.
 *
 * The IWDG is a 12-bit down-counter that decrements once per tick and resets
 * the MCU when it reaches 0. Each feed reloads it with reload, so feed
 * may happen at any time as long as the counter never reaches 0:
 *
 *   reload ... 1 | 0
 *   feed OK      | reset
 *
 * Once started, the IWDG cannot be stopped until the next reset.
 *
 * prescaler: IWDG_DIV_4..IWDG_DIV_256.
 * reload: 0..IWDG_RELOAD_MAX, counter start value (also used by each feed).
 *
 * Counter tick [sec] = divider / LSI_Hz. Measured from start/feed:
 *   timeout = (reload + 1) ticks.
 * Example: IWDG_DIV_32, reload 0xFFF with a 32 kHz LSI -> 1 ms tick,
 *   feed within 4096 ms. LSI is imprecise, so leave margin.
 *
 * Returns true on success, false for invalid input or if register updates time out.
 */
bool iwdg_start(iwdg_prescaler_t prescaler, uint32_t reload);

/* Reload the running watchdog counter using the configured reload value. */
void iwdg_feed(void);

/* Set watchdog behavior on debugger halt: true pauses, false keeps running. */
void iwdg_debug_freeze(bool freeze);

#endif /* IWDG_H */
