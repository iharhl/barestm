#ifndef IWDG_H
#define IWDG_H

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
 * prescaler: IWDG_DIV_4..IWDG_DIV_256; reload: 0..IWDG_RELOAD_MAX.
 * Timeout [sec] = (reload + 1) * divider / LSI_Hz.
 * Returns 1 on success, 0 for invalid input or if register updates time out.
 */
int iwdg_start(iwdg_prescaler_t prescaler, uint32_t reload);

/* Reload the running watchdog counter using the configured reload value. */
void iwdg_refresh(void);

/* Set watchdog behavior on debugger halt: nonzero pauses, zero keeps running. */
void iwdg_debug_freeze(int freeze);

#endif /* IWDG_H */
