#include "mem.h"

void *memcpy(void *dest, const void *src, size_t num)
{
    unsigned char *dest_bytes      = (unsigned char *)dest;
    const unsigned char *src_bytes = (const unsigned char *)src;

    while (num != 0U) {
        *dest_bytes++ = *src_bytes++;
        num--;
    }

    return dest;
}

void *memset(void *ptr, int value, size_t num)
{
    unsigned char *ptr_bytes = (unsigned char *)ptr;
    const unsigned char byte = (unsigned char)value;

    while (num != 0U) {
        *ptr_bytes++ = byte;
        num--;
    }

    return ptr;
}
