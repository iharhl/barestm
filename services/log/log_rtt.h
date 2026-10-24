#ifndef LOG_RTT_H
#define LOG_RTT_H

#include <stddef.h>
#include <stdint.h>

/*
 * SEGGER RTT channel 0 backend for LOG_* (see log.h).
 *
 * The control block is in .bss and initialized lazily by the first write
 * after runtime_init. No explicit initialization is needed.
 *
 * Each write is accepted whole or dropped if it does not fit. Logs are
 * best-effort: reset or firmware handoff can overwrite unread data
 * because images reuse SRAM.
 */

void log_rtt_write_str(const char *text);
void log_rtt_write_strn(const char *text, size_t max_len);
void log_rtt_write_hex32(uint32_t value);

#endif /* LOG_RTT_H */
