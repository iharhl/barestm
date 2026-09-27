#ifndef MEM_H
#define MEM_H

/*
 * Freestanding memcpy / memset. Compiled into barestm::startup.
 * We force GCC to call these instead of a compiler builtin.
 */

#include <stddef.h>

void *memcpy(void *dest, const void *src, size_t num);
void *memset(void *ptr, int value, size_t num);

#endif /* MEM_H */
