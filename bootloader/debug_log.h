#ifndef BOOTLOADER_DEBUG_LOG_H
#define BOOTLOADER_DEBUG_LOG_H

#include <stdint.h>

#if BOOTLOADER_DEBUG_LOG_ENABLE

#include "usart.h"

#define DEBUG_LOG_TEXT(text) ((void)usart_write_str((text), 0U))
#define DEBUG_LOG_TEXT_N(text, max_len) \
    ((void)usart_write_strn((text), (max_len), 0U))
#define DEBUG_LOG_HEX32(value) ((void)usart_write_hex32((value), 0U))
#define DEBUG_LOG_FLUSH()      ((void)usart_flush(0U))

#else

#define DEBUG_LOG_TEXT(text) \
    do {                     \
    } while (0)
#define DEBUG_LOG_TEXT_N(text, max_len) \
    do {                                \
    } while (0)
#define DEBUG_LOG_HEX32(value) \
    do {                       \
    } while (0)
#define DEBUG_LOG_FLUSH() \
    do {                  \
    } while (0)

#endif

#endif /* BOOTLOADER_DEBUG_LOG_H */
