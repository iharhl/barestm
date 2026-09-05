#ifndef MALLOC_H
#define MALLOC_H

/*
 * Lightweight malloc / free / realloc / calloc.
 *
 * Link barestm::malloc:
 *     target_link_libraries(my_fw PRIVATE barestm::malloc)
 *
 * 4-byte alignment only; do not use for uint64_t / double on Cortex-M0+.
 * Do not call from interrupt context. Nested critical sections are safe:
 * the allocator saves and restores PRIMASK. Pointers outside the heap are
 * ignored. In-heap corruption / double-free calls system_halt().
 *
 * Design: docs/malloc.md.
 */

#include <stdint.h>

#if defined(BARESTM_HAS_RTOS) && (BARESTM_HAS_RTOS)
#error "barestm::malloc cannot be linked with barestm::rtos_preempt"
#endif

void *malloc(uint32_t size);
void free(void *ptr);
void *realloc(void *ptr, uint32_t size);
void *calloc(uint32_t nmemb, uint32_t size);

#endif /* MALLOC_H */
