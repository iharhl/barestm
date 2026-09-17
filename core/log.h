#ifndef LOG_H
#define LOG_H

#include <stdint.h>

/*
 * Opt-in debug logging over the linked backend: USART1 (PA0/PA1, 115200 8N1)
 * or SEGGER RTT channel 0.
 *
 * Link barestm::log_usart or barestm::log_rtt to enable: it defines
 * BARESTM_LOG_ENABLE and the matching BARESTM_LOG_BACKEND_*.
 * barestm::log_usart also makes the shared isr_reset bring
 * the console up before the C runtime. Without it, every macro below
 * compiles to nothing.
 *
 * USART backend: blocking polled writes with no wait limit. RTT backend:
 * non-blocking, drops individual writes that do not fit the ring buffer.
 */

#if defined(BARESTM_LOG_ENABLE) && BARESTM_LOG_ENABLE

#if defined(BARESTM_LOG_BACKEND_UART) && defined(BARESTM_LOG_BACKEND_RTT)
#error "barestm::log_usart and barestm::log_rtt are mutually exclusive backends"
#endif

#if !defined(BARESTM_LOG_BACKEND_UART) && !defined(BARESTM_LOG_BACKEND_RTT)
#error \
    "BARESTM_LOG_ENABLE requires a backend: link barestm::log_usart or barestm::log_rtt"
#endif

#if defined(BARESTM_LOG_BACKEND_UART)

#include "usart.h"

#define LOG_TEXT(text) ((void)usart_write_str((text), 0U))
#define LOG_TEXT_N(text, max_len) \
    ((void)usart_write_strn((text), (max_len), 0U))
#define LOG_HEX32(value) ((void)usart_write_hex32((value), 0U))
#define LOG_FLUSH()      ((void)usart_flush(0U))

#elif defined(BARESTM_LOG_BACKEND_RTT)

#include "log_rtt.h"

#define LOG_TEXT(text)            ((void)rtt_write_str((text)))
#define LOG_TEXT_N(text, max_len) ((void)rtt_write_strn((text), (max_len)))
#define LOG_HEX32(value)          ((void)rtt_write_hex32((value)))
#define LOG_FLUSH()               ((void)0)

#endif

#else

#define LOG_TEXT(text)            ((void)0)
#define LOG_TEXT_N(text, max_len) ((void)0)
#define LOG_HEX32(value)          ((void)0)
#define LOG_FLUSH()               ((void)0)

#endif

#endif /* LOG_H */
