#ifndef RCC_H
#define RCC_H

/*
 * Minimal RCC (Reset & Clock Control) driver.
 *
 * After reset, most peripheral clocks are gated off. The bootloader
 * must enable each peripheral's clock before accessing its registers.
 *
 * Provides the clock gates needed by the current CRC and USART drivers.
 */

/*
 * Enable the AHB clock gate for the CRC peripheral.
 * Must be called before any CRC register access.
 */
void rcc_enable_crc_clock(void);

/* Enable the GPIOA I/O port clock before touching GPIOA registers. */
void rcc_enable_gpioa_clock(void);

/* Enable the APB2 clock for USART1 before touching USART1 registers. */
void rcc_enable_usart1_clock(void);

#endif
