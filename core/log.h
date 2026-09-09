#ifndef LOG_H
#define LOG_H

#include <stdint.h>

/*
 * Opt-in debug logging over USART1 (PA0/PA1, 115200 8N1).
 *
 * Link barestm::log to enable: it defines BARESTM_LOG_ENABLE and makes the
 * shared isr_reset bring the console up before the C runtime. Without it,
 * every macro below compiles to nothing (no flash, no RAM cost).
 *
 * All output is blocking polled writes with no wait limit.
 */

#if defined(BARESTM_LOG_ENABLE) && BARESTM_LOG_ENABLE

#include "usart.h"

#define LOG_TEXT(text) ((void)usart_write_str((text), 0U))
#define LOG_TEXT_N(text, max_len) \
    ((void)usart_write_strn((text), (max_len), 0U))
#define LOG_HEX32(value) ((void)usart_write_hex32((value), 0U))
#define LOG_FLUSH()      ((void)usart_flush(0U))

#else

#define LOG_TEXT(text) \
    do {               \
    } while (0)
#define LOG_TEXT_N(text, max_len) \
    do {                          \
    } while (0)
#define LOG_HEX32(value) \
    do {                 \
    } while (0)
#define LOG_FLUSH() \
    do {            \
    } while (0)

#endif

#endif /* LOG_H */
