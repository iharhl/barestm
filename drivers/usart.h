#ifndef USART_H
#define USART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Result of a non-blocking receive attempt. */
typedef enum {
    USART_RX_ERROR = -1,
    USART_RX_EMPTY = 0,
    USART_RX_DATA  = 1
} usart_rx_status_t;

/*
 * Initialize console: USART1 on PA0(TX)/PA1(RX), 8-N-1 polling with FIFOs.
 * Used by IAP, crash-dump UART, and the debug log.
 * brr is the USARTDIV value for 16x oversampling.
 *
 * Returns true on success and false when brr is outside the valid 1..0xFFFF range.
 */
bool usart_console_init(uint32_t brr);

/*
 * Enable USART1 as 8-N-1 poll + FIFO. Does not touch GPIO; the caller muxes
 * pins (or uses usart_console_init). Same brr rule as usart_console_init.
 */
bool usart_enable(uint32_t brr);

/* Flush TX, disable USART1, restore PA0/PA1 to analog, gate USART1/GPIOA.
   No-op if the USART1 clock is already off. */
void usart_console_deinit(void);

bool usart_write_byte(uint8_t byte, uint32_t poll_limit);
bool usart_write(const uint8_t *data, size_t byte_count, uint32_t poll_limit);

usart_rx_status_t usart_read_byte(uint8_t *byte);

bool usart_write_str(const char *text, uint32_t poll_limit);
bool usart_write_strn(const char *text, size_t max_len, uint32_t poll_limit);
bool usart_write_hex32(uint32_t value, uint32_t poll_limit);

/* Flush the complete transmit shift register. */
bool usart_flush(uint32_t poll_limit);

#endif /* USART_H */
