#ifndef LOG_H
#define LOG_H

#include <stdint.h>

/*
 * Opt-in debug logging over the linked backend: USART1 (PA0/PA1, 115200 8N1)
 * or SEGGER RTT channel 0.
 *
 * Link barestm::log_usart or barestm::log_rtt to enable: it defines
 * the matching BARESTM_LOG_BACKEND_* flag.
 * barestm::log_usart also makes the shared isr_reset bring
 * the console up before the C runtime. Without either backend, every macro below
 * compiles to nothing.
 *
 * USART backend: blocking polled writes with no wait limit. RTT backend:
 * non-blocking, drops individual writes that do not fit the ring buffer.
 */

#if LOG_USART_ENABLED && LOG_RTT_ENABLED
#error "barestm::log_usart and barestm::log_rtt are mutually exclusive backends"
#endif

#if LOG_USART_ENABLED

#include "usart.h"

#define LOG_TEXT(text) ((void)usart_write_str((text), 0U))
#define LOG_TEXT_N(text, max_len) \
    ((void)usart_write_strn((text), (max_len), 0U))
#define LOG_HEX32(value) ((void)usart_write_hex32((value), 0U))
#define LOG_FLUSH()      ((void)usart_flush(0U))

#elif LOG_RTT_ENABLED

#include "log_rtt.h"

#define LOG_TEXT(text)            ((void)rtt_write_str((text)))
#define LOG_TEXT_N(text, max_len) ((void)rtt_write_strn((text), (max_len)))
#define LOG_HEX32(value)          ((void)rtt_write_hex32((value)))
#define LOG_FLUSH()               ((void)0)

#else

#define LOG_TEXT(text)            ((void)0)
#define LOG_TEXT_N(text, max_len) ((void)0)
#define LOG_HEX32(value)          ((void)0)
#define LOG_FLUSH()               ((void)0)

#endif

#endif /* LOG_H */
