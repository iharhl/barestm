#ifndef RCC_H
#define RCC_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Minimal RCC (Reset & Clock Control) driver.
 */

/*
 * Start the 32.768 kHz LSE and wait for it to be ready.
 *
 * drive: one of the device pack's RCC_LSE_DRIVE_* levels. Ignored if
 *   bypass is true.
 * bypass: set if external clock signal (not just crystal) is supplied.
 *   Turns off the internal amplifier that drives the crystal.
 *
 * LSE survives system resets (status, drive and bypass are kept) and
 * it only waits for the ready bit (< 100 ms).
 *
 * Crystal startup takes about 2 s and this blocks for up to ~4 s
 * (~6.5 s in Debug builds). Call it before starting the IWDG, or give a
 * running IWDG a longer period.
 *
 * Returns true when ready bit is set, false for invalid drive or on timeout.
 */
bool rcc_lse_start(uint32_t drive, bool bypass);

/* Returns true if the LSE is stable and ready to use. */
bool rcc_lse_ready(void);

/* Stop LSE. */
void rcc_lse_stop(void);

/* Enable the AHB clock gate for the CRC peripheral. */
void rcc_enable_crc_clock(void);
void rcc_disable_crc_clock(void);

/* Enable the GPIOA I/O port clock before touching GPIOA registers. */
void rcc_enable_gpioa_clock(void);
void rcc_disable_gpioa_clock(void);

/* Enable the APB2 clock for USART1 before touching USART1 registers. */
void rcc_enable_usart1_clock(void);
void rcc_disable_usart1_clock(void);

/* Enable the APB1 clock for the window watchdog peripheral. */
void rcc_enable_wwdg_clock(void);

/* Enable the APB1 clock for the debug peripheral. */
void rcc_enable_debug_clock(void);

#endif /* RCC_H */
