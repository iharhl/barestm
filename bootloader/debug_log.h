#ifndef BOOTLOADER_DEBUG_LOG_H
#define BOOTLOADER_DEBUG_LOG_H

#include <stdint.h>

#if BOOTLOADER_DEBUG_LOG_ENABLE

#include "usart.h"

#define DEBUG_LOG_TEXT(text)        ((void)usart_write_str((text), 0U))
#define DEBUG_LOG_HEX32(value)      ((void)usart_write_hex32((value), 0U))
#define DEBUG_LOG_FLUSH()           usart_flush()

#else

/* Disabled calls do not evaluate their arguments or reserve formatter code. */
#define DEBUG_LOG_TEXT(text)        do { } while (0)
#define DEBUG_LOG_HEX32(value)      do { } while (0)
#define DEBUG_LOG_FLUSH()           do { } while (0)

#endif

#endif /* BOOTLOADER_DEBUG_LOG_H */
