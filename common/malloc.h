/*
 * Lightweight malloc / free / realloc / calloc + memcpy / memset for
 * bare-metal firmware.
 *
 * To use, link stm32c011::malloc in your CMake target:
 *     target_link_libraries(my_fw PRIVATE stm32c011::malloc)
 *
 * Design:
 *   - First-fit free list with immediate coalescing on free().
 *   - Block header: 4-byte packed word (field `hdr`) containing:
 *         bits 31:16 = magic (0xCAFE)
 *         bits 15:1  = block size in bytes (always 4-byte aligned)
 *         bit  0     = used (1) / free (0)
 *   - Free blocks store the next link as a uint32_t byte offset from
 *     heap start in the first 4 bytes of their payload.
 *   - Minimum block: 8 bytes (header + offset slot).
 *   - Heap runs from _sheap (end of .noinit) up to _estack minus
 *     MALLOC_STACK_MARGIN. The stack grows downward from _estack.
 *     No hardware collision detection.
 *   - IRQs are disabled around every heap mutation so thread-mode callers
 *     are safe against preemption.
 *   - In-heap double-free / realloc of an already-freed block, and
 *     corrupt headers, half the system. Pointers outside the heap
 *     are ignored.
 *
 * Limitations:
 *   - 4-byte alignment only. Not suitable for uint64_t / double on
 *     Cortex-M0+ (unaligned access traps). Use static 8-byte-aligned
 *     buffers for those types.
 *   - Thread-mode safe, but do NOT call from interrupt context -
 *     PRIMASK is not saved/restored.
 */
#ifndef MALLOC_H
#define MALLOC_H

#include <stddef.h>
#include <stdint.h>

void *malloc(uint32_t size);
void free(void *ptr);
void *realloc(void *ptr, uint32_t size);
void *calloc(uint32_t nmemb, uint32_t size);

void *memcpy(void *dest, const void *src, size_t n);
void *memset(void *s, int c, size_t n);

#endif
