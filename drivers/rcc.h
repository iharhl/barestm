#ifndef RCC_H
#define RCC_H

#include <stdint.h>

/*
 * Minimal RCC (Reset & Clock Control) driver.
 */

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

/* Return the RCC_CSR2 reset-cause flags. */
uint32_t rcc_reset_flags(void);

/* Clear all RCC_CSR2 reset-cause flags. */
void rcc_clear_reset_flags(void);

#endif /* RCC_H */
