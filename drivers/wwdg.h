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
 * prescaler: a WWDG_DIV_* supported by the device; reload/window: 0x40..0x7F.
 * reload sets the counter; window sets the highest value allowing refresh.
 * early_warning: 0 disables, 1 enables an interrupt at counter 0x40.
 * Configure the interrupt handler and NVIC separately.
 * Counter tick [sec] = 4096 * divider / PCLK_Hz.
 * Returns 1 on success, 0 for invalid input or an already running watchdog.
 */
int wwdg_start(wwdg_prescaler_t prescaler,
               uint32_t reload,
               uint32_t window,
               int early_warning);

/*
 * Reload the running watchdog counter. reload must be 0x40..0x7F.
 * Refresh when the current counter is between 0x40 and window (inclusive).
 * Refreshing above window or letting the counter fall below 0x40 resets the MCU.
 * Returns 1 after writing, 0 for invalid reload without writing.
 */
int wwdg_refresh(uint32_t reload);

/* Return 1 if the early-warning flag (raised at counter 0x40) is set, else 0. */
int wwdg_early_warning_pending(void);

/* Clear the early-warning flag. */
void wwdg_clear_early_warning(void);

/* Set watchdog behavior on debugger halt: nonzero pauses, zero keeps running. */
void wwdg_debug_freeze(int freeze);

#endif /* WWDG_H */
