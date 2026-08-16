#include "usart_host.h"

#include <string.h>

#include "unity.h"

usart_host_t usart_host;

static uint8_t rx_buf[32];
static size_t rx_len;
static size_t rx_pos;

void usart_host_reset(void)
{
    memset(&usart_host, 0, sizeof(usart_host));
    memset(rx_buf, 0, sizeof(rx_buf));
    rx_len                = 0U;
    rx_pos                = 0U;
    usart_host.fail_after = -1;
    usart_host.flush_ok   = 1;
}

void usart_host_queue_rx(const uint8_t *data, size_t len)
{
    TEST_ASSERT_TRUE(rx_len + len <= sizeof(rx_buf));
    memcpy(rx_buf + rx_len, data, len);
    rx_len += len;
}

int usart_8n1_poll_enable(uint32_t brr)
{
    (void)brr;
    return 1;
}

int usart_console_init(uint32_t brr)
{
    return usart_8n1_poll_enable(brr);
}

void usart_console_deinit(void) {}

int usart_write_byte(uint8_t byte, uint32_t poll_limit)
{
    (void)poll_limit;
    if ((usart_host.fail_after >= 0 &&
         usart_host.tx_len >= (size_t)usart_host.fail_after) ||
        usart_host.tx_len + 1U >= sizeof(usart_host.tx)) {
        return 0;
    }

    usart_host.tx[usart_host.tx_len++] = byte;
    usart_host.tx[usart_host.tx_len]   = '\0';
    if (usart_host.on_tx_byte != 0) {
        usart_host.on_tx_byte(byte);
    }
    return 1;
}

int usart_write(const uint8_t *data, size_t byte_count, uint32_t poll_limit)
{
    for (size_t i = 0U; i < byte_count; i++) {
        if (!usart_write_byte(data[i], poll_limit)) {
            return 0;
        }
    }
    return 1;
}

usart_rx_status_t usart_read_byte(uint8_t *byte)
{
    if (rx_pos < rx_len) {
        uint8_t value = rx_buf[rx_pos++];
        if (byte == 0) {
            return USART_RX_ERROR;
        }
        *byte = value;
        return USART_RX_DATA;
    }

    if (usart_host.rx_more != 0) {
        const usart_rx_status_t extra = usart_host.rx_more(byte);

        if (extra != USART_RX_EMPTY) {
            return extra;
        }
    }

    if (usart_host.on_rx_empty != 0) {
        usart_host.on_rx_empty();
    }
    return USART_RX_EMPTY;
}

int usart_write_strn(const char *text, size_t max_len, uint32_t poll_limit)
{
    if (text == 0) {
        return 0;
    }

    for (size_t i = 0U; i < max_len && text[i] != '\0'; i++) {
        if (!usart_write_byte((uint8_t)text[i], poll_limit)) {
            return 0;
        }
    }
    return 1;
}

int usart_write_str(const char *text, uint32_t poll_limit)
{
    return usart_write_strn(text, ~(size_t)0, poll_limit);
}

int usart_write_hex32(uint32_t value, uint32_t poll_limit)
{
    static const char hex[] = "0123456789ABCDEF";

    if (!usart_write_str("0x", poll_limit)) {
        return 0;
    }

    for (unsigned shift = 28U;; shift -= 4U) {
        if (!usart_write_byte((uint8_t)hex[(value >> shift) & 0x0FU],
                              poll_limit)) {
            return 0;
        }
        if (shift == 0U) {
            break;
        }
    }
    return 1;
}

int usart_flush(uint32_t poll_limit)
{
    (void)poll_limit;
    return usart_host.flush_ok;
}
