#ifndef USART_H
#define USART_H

/**
 * @file
 * @brief Polled USART1 driver for the console.
 *
 * Every write takes a poll_limit: the most status polls to wait for each byte,
 * or 0 to wait without a limit.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief Result of a non-blocking receive attempt. */
typedef enum {
    USART_RX_ERROR = -1, /**< receive error, or a null byte pointer */
    USART_RX_EMPTY = 0,  /**< no byte waiting */
    USART_RX_DATA  = 1   /**< one byte received */
} usart_rx_status_t;

/**
 * @brief Initialize console: USART1 on PA0(TX)/PA1(RX), 8-N-1 polling with
 * FIFOs.
 *
 * Used by IAP, crash-dump UART, and the debug log.
 *
 * @param brr USARTDIV value for 16x oversampling, 1..0xFFFF.
 *
 * @retval true  Initialized.
 * @retval false @p brr is out of range.
 */
bool usart_console_init(uint32_t brr);

/**
 * @brief Enable USART1 as 8-N-1 poll + FIFO.
 *
 * Does not touch GPIO; the caller muxes pins (or uses usart_console_init).
 *
 * @param brr Same rule as usart_console_init.
 *
 * @retval true  Enabled.
 * @retval false @p brr is out of range.
 */
bool usart_enable(uint32_t brr);

/**
 * @brief Flush TX, disable USART1, restore PA0/PA1 to analog, gate
 * USART1/GPIOA.
 *
 * No-op if the USART1 clock is already off.
 */
void usart_console_deinit(void);

/**
 * @brief Write one byte once the transmit FIFO has room.
 *
 * @param byte       Byte to send.
 * @param poll_limit Status polls to wait, 0 for no limit.
 *
 * @retval true  Queued for transmit.
 * @retval false Timed out.
 */
bool usart_write_byte(uint8_t byte, uint32_t poll_limit);

/**
 * @brief Write @p byte_count bytes, stopping at the first timeout.
 *
 * @param data       Bytes to send.
 * @param byte_count Bytes in @p data.
 * @param poll_limit Status polls to wait for each byte, 0 for no limit.
 *
 * @retval true  All bytes queued.
 * @retval false A byte timed out.
 */
bool usart_write(const uint8_t *data, size_t byte_count, uint32_t poll_limit);

/**
 * @brief Read one byte if one is waiting. Never blocks.
 *
 * A receive error clears the error flags and drops the corrupt byte.
 *
 * @param[out] byte Receives the byte. Null drops it and returns
 *                  USART_RX_ERROR.
 *
 * @return USART_RX_DATA, USART_RX_EMPTY or USART_RX_ERROR.
 */
usart_rx_status_t usart_read_byte(uint8_t *byte);

/**
 * @brief Write a NUL-terminated string.
 *
 * @param text       String to send. Null returns false.
 * @param poll_limit Status polls to wait for each byte, 0 for no limit.
 *
 * @retval true  All bytes queued.
 * @retval false @p text is null, or a byte timed out.
 */
bool usart_write_str(const char *text, uint32_t poll_limit);

/**
 * @brief Write a string, stopping at its NUL or after @p max_len bytes.
 *
 * @param text       String to send. Null returns false.
 * @param max_len    Most bytes to send.
 * @param poll_limit Status polls to wait for each byte, 0 for no limit.
 *
 * @retval true  All bytes queued.
 * @retval false @p text is null, or a byte timed out.
 */
bool usart_write_strn(const char *text, size_t max_len, uint32_t poll_limit);

/**
 * @brief Write @p value as "0x" and 8 uppercase hex digits.
 *
 * @param value      Value to print.
 * @param poll_limit Status polls to wait for each byte, 0 for no limit.
 *
 * @retval true  All bytes queued.
 * @retval false A byte timed out.
 */
bool usart_write_hex32(uint32_t value, uint32_t poll_limit);

/**
 * @brief Flush the complete transmit shift register.
 *
 * @param poll_limit Status polls to wait, 0 for no limit.
 *
 * @retval true  Transmission complete.
 * @retval false Timed out.
 */
bool usart_flush(uint32_t poll_limit);

#endif /* USART_H */
