#include "malloc.h"

void *memcpy(void *dest, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;

    while (n != 0U) {
        *d++ = *s++;
        n--;
    }

    return dest;
}

void *memset(void *s, int c, size_t n)
{
    unsigned char *p = (unsigned char *)s;

    while (n != 0U) {
        *p++ = (unsigned char)c;
        n--;
    }

    return s;
}
