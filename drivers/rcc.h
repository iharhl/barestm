#ifndef RCC_H
#define RCC_H

/*
 * Minimal RCC (Reset & Clock Control) driver.
 *
 * After reset, most peripheral clocks are gated off. The bootloader
 * must enable each peripheral's clock before accessing its registers.
 *
 * Currently provides CRC clock enable only; expand as more drivers
 * are added (GPIO, USART, SPI, etc.).
 */

/*
 * Enable the AHB clock gate for the CRC peripheral.
 * Must be called before any CRC register access.
 */
void rcc_enable_crc_clock(void);

#endif
