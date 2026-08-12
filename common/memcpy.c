#include "malloc.h"

void *memcpy(void *dest, const void *src, size_t n)
{
    unsigned char *d       = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;

    /*
     * Optional word path: faster for aligned bulk copies,
     * but kept out to save memory (for now).
     */
    // if (n >= 4U && (((uintptr_t)d | (uintptr_t)s) & 3U) == 0U) {
    //     uint32_t *dw = (uint32_t *)(void *)d;
    //     const uint32_t *sw = (const uint32_t *)(const void *)s;
    //     while (n >= 4U) {
    //         *dw++ = *sw++;
    //         n -= 4U;
    //     }
    //     d = (unsigned char *)dw;
    //     s = (const unsigned char *)sw;
    // }

    while (n != 0U) {
        *d++ = *s++;
        n--;
    }

    return dest;
}

void *memset(void *s, int c, size_t n)
{
    unsigned char *p         = (unsigned char *)s;
    const unsigned char byte = (unsigned char)c;

    /*
     * Optional word path: replicate byte into a word and store 4 B at
     * a time when dst is aligned. Kept out to save memory (for now).
     */
    // if (n >= 4U && ((uintptr_t)p & 3U) == 0U) {
    //     uint32_t word = (uint32_t)byte * 0x01010101U;
    //     uint32_t *pw = (uint32_t *)(void *)p;
    //     while (n >= 4U) {
    //         *pw++ = word;
    //         n -= 4U;
    //     }
    //     p = (unsigned char *)pw;
    // }

    while (n != 0U) {
        *p++ = byte;
        n--;
    }

    return s;
}
