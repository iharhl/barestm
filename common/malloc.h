#ifndef MALLOC_H
#define MALLOC_H

/*
 * Lightweight malloc / free / realloc / calloc + memcpy / memset.
 *
 * Link stm32c011::malloc:
 *     target_link_libraries(my_fw PRIVATE stm32c011::malloc)
 *
 * 4-byte alignment only; do not use for uint64_t / double on Cortex-M0+.
 * Do not call from interrupt context (PRIMASK is not saved/restored).
 * Pointers outside the heap are ignored. In-heap corruption / double-free
 * calls system_halt(). Design: docs/malloc.md.
 */

#include <stddef.h>
#include <stdint.h>

void *malloc(uint32_t size);
void free(void *ptr);
void *realloc(void *ptr, uint32_t size);
void *calloc(uint32_t nmemb, uint32_t size);

void *memcpy(void *dest, const void *src, size_t n);
void *memset(void *s, int c, size_t n);

#endif /* MALLOC_H */
