#ifndef MEM_H
#define MEM_H

/*
 * Freestanding memcpy / memset. Compiled into barestm::startup.
 * -fno-builtin-memcpy / -fno-builtin-memset force GCC to call these
 * instead of a compiler builtin.
 */

#include <stddef.h>

void *memcpy(void *dest, const void *src, size_t n);
void *memset(void *s, int c, size_t n);

#endif /* MEM_H */
