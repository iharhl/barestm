#ifndef MALLOC_H
#define MALLOC_H

/**
 * @file
 * @brief Lightweight malloc / free / realloc / calloc.
 *
 * Link barestm::malloc:
 *     target_link_libraries(my_fw PRIVATE barestm::malloc)
 *
 * 4-byte alignment only; do not use for uint64_t / double on Cortex-M0+.
 * Do not call from interrupt context. Nested critical sections are safe:
 * the allocator saves and restores PRIMASK. Pointers outside the heap are
 * ignored. In-heap corruption / double-free calls system_panic().
 *
 * Design: docs/malloc.md.
 */

#include <stddef.h>

#ifdef RTOS_ENABLED
#error "barestm::malloc cannot be linked with barestm::rtos_preempt"
#endif

/**
 * @brief Allocate @p size bytes, uninitialized.
 *
 * @param size Bytes to allocate.
 *
 * @return The allocation, or NULL for zero size or failure.
 */
void *malloc(size_t size);

/**
 * @brief Release an allocation for reuse.
 *
 * @param ptr Allocation to release. NULL is a no-op.
 */
void free(void *ptr);

/**
 * @brief Resize an allocation, possibly moving it; preserves existing data up
 * to the smaller size.
 *
 * @param ptr  Allocation to resize. NULL acts as malloc.
 * @param size New size. Zero frees and returns NULL.
 *
 * @return The resized allocation, or NULL. On allocation failure the original
 *         block is left intact.
 */
void *realloc(void *ptr, size_t size);

/**
 * @brief Allocate @p num elements of @p size bytes, zeroed.
 *
 * @param num  Element count.
 * @param size Bytes per element.
 *
 * @return The allocation, or NULL for zero size, multiplication overflow, or
 *         allocation failure.
 */
void *calloc(size_t num, size_t size);

#endif /* MALLOC_H */
