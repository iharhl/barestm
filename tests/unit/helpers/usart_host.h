#ifndef USART_HOST_H
#define USART_HOST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "usart.h"

/*
 * Host stand-in for drivers/usart.c. Captures TX, feeds RX from a queue,
 * and implements write_str / write_hex32 on write_byte like the driver.
 *
 * Protocol-specific extras (IAP image stream, SysTick on empty RX) hook
 * through the function pointers; left NULL for non-IAP tests.
 */

#define USART_HOST_TX_SIZE 4096U

typedef struct {
    uint8_t tx[USART_HOST_TX_SIZE];
    size_t tx_len;
    int fail_after;
    bool flush_ok;
    usart_rx_status_t (*rx_more)(uint8_t *byte);
    void (*on_rx_empty)(void);
    void (*on_tx_byte)(uint8_t byte);
} usart_host_t;

extern usart_host_t usart_host;

void usart_host_reset(void);
void usart_host_queue_rx(const uint8_t *data, size_t len);

#endif /* USART_HOST_H */
