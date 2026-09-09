#ifndef BL_LOG_H
#define BL_LOG_H

#include <stdint.h>

#if BL_DEBUG_LOG_ENABLE

#include "usart.h"

#define BL_LOG_TEXT(text) ((void)usart_write_str((text), 0U))
#define BL_LOG_TEXT_N(text, max_len) \
    ((void)usart_write_strn((text), (max_len), 0U))
#define BL_LOG_HEX32(value) ((void)usart_write_hex32((value), 0U))
#define BL_LOG_FLUSH()      ((void)usart_flush(0U))

#else

#define BL_LOG_TEXT(text) \
    do {                  \
    } while (0)
#define BL_LOG_TEXT_N(text, max_len) \
    do {                             \
    } while (0)
#define BL_LOG_HEX32(value) \
    do {                    \
    } while (0)
#define BL_LOG_FLUSH() \
    do {               \
    } while (0)

#endif

#endif /* BL_LOG_H */
