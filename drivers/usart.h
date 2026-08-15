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
 * brr is the USARTDIV value for 16x oversampling.
 *
 * Returns 1 on success and 0 when brr is outside the valid 1..0xFFFF range.
 */
int usart_init(uint32_t brr);

/* Disable USART1, restore PA0/PA1 to analog, and gate USART1/GPIOA clocks.
   No-op if the USART1 clock is already off. */
void usart_deinit(void);

int usart_write_byte(uint8_t byte, uint32_t poll_limit);
/* Buffered TX for the future use; unused by current callers. */
int usart_write(const uint8_t *data, size_t byte_count, uint32_t poll_limit);

usart_rx_status_t usart_read_byte(uint8_t *byte);

int usart_write_str(const char *text, uint32_t poll_limit);
int usart_write_strn(const char *text, size_t max_len, uint32_t poll_limit);
int usart_write_hex32(uint32_t value, uint32_t poll_limit);

/* Flush the complete transmit shift register. */
int usart_flush(uint32_t poll_limit);

#endif /* USART_H */
