#ifndef USART_H
#define USART_H

#include <stddef.h>
#include <stdint.h>

/* Result of a non-blocking receive attempt. */
typedef enum {
    USART_RX_ERROR = -1,
    USART_RX_EMPTY = 0,
    USART_RX_DATA  = 1
} usart_rx_status_t;

/*
 * Initialise USART1 as an 8-N-1 polling UART on PA0 (TX) and PA1 (RX).
 * brr is the USARTDIV value for 16x oversampling (see STM32C011_USART_BRR
 * from the common package CMake).
 *
 * Returns 1 on success and 0 when brr is outside the valid 1..0xFFFF range.
 */
int usart_init(uint32_t brr);

/* Blocking transmit helpers. */
void usart_write_byte(uint8_t byte);
void usart_write(const uint8_t *data, size_t byte_count);

/*
 * Polling receive helpers. usart_read_byte() returns USART_RX_DATA when a
 * byte was stored, USART_RX_EMPTY when no byte is ready, and USART_RX_ERROR
 * after clearing a hardware receive error. The blocking helper waits until
 * a data byte arrives and discards errored bytes.
 */
usart_rx_status_t usart_read_byte(uint8_t *byte);
uint8_t usart_read_byte_blocking(void);

/*
 * Bounded byte/flush helpers for fault reporting. A zero poll_limit fails
 * without touching the peripheral; a non-zero limit bounds each wait.
 */
int usart_write_byte_timeout(uint8_t byte, uint32_t poll_limit);
int usart_flush_timeout(uint32_t poll_limit);

/*
 * Shared diagnostic formatters. poll_limit == 0 waits forever; non-zero
 * bounds each individual byte wait (used by crash-dump UART).
 */
int usart_write_str(const char *text, uint32_t poll_limit);
int usart_write_hex32(uint32_t value, uint32_t poll_limit);

/* Flush the complete transmit shift register without a timeout. */
void usart_flush(void);

#endif /* USART_H */
