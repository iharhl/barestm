#ifndef MEM_H
#define MEM_H

/**
 * @file
 * @brief Freestanding memcpy / memset, compiled into barestm::startup.
 *
 * With no C library, GCC calls these for struct copies and
 * zero-initialization.
 */

#include <stddef.h>

void *memcpy(void *dest, const void *src, size_t num);
void *memset(void *ptr, int value, size_t num);

#endif /* MEM_H */
