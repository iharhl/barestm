#ifndef LOG_RTT_H
#define LOG_RTT_H

#include <stddef.h>
#include <stdint.h>

/**
 * @file
 * @brief SEGGER RTT channel 0 backend for LOG_* (see log.h).
 *
 * The control block is in .bss and initialized lazily by the first write
 * after runtime_init. No explicit initialization is needed.
 *
 * Each write is accepted whole or dropped if it does not fit. Logs are
 * best-effort: reset or firmware handoff can overwrite unread data
 * because images reuse SRAM.
 */

/**
 * @brief Write a NUL-terminated string.
 *
 * @param text String to write. Null is ignored.
 */
void log_rtt_write_str(const char *text);

/**
 * @brief Write a string, stopping at its NUL or after @p max_len bytes.
 *
 * @param text    String to write. Null is ignored.
 * @param max_len Most bytes to write.
 */
void log_rtt_write_strn(const char *text, size_t max_len);

/**
 * @brief Write @p value as "0x" and 8 uppercase hex digits.
 *
 * @param value Value to write.
 */
void log_rtt_write_hex32(uint32_t value);

#endif /* LOG_RTT_H */
