#ifndef LOG_RTT_H
#define LOG_RTT_H

#include <stddef.h>
#include <stdint.h>

/*
 * SEGGER RTT channel 0 backend for LOG_* (see log.h). Each write is
 * accepted whole or dropped if it does not fit. Lines assembled across
 * calls can be partially dropped or interleaved with other writers.
 *
 * The control block is in .bss and initialized lazily by the first write
 * after runtime_init. No explicit initialization is needed.
 *
 * Flush is a no-op. Logs are best-effort: reset or firmware handoff can
 * overwrite unread data because images reuse SRAM.
 *
 * Default RAM cost: 72 B control block + 256 B up + 16 B down = 344 B
 * on Cortex-M0+.
 */

void rtt_write_str(const char *text);
void rtt_write_strn(const char *text, size_t max_len);
void rtt_write_hex32(uint32_t value);

#endif /* LOG_RTT_H */
