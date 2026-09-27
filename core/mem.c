#include "mem.h"

void *memcpy(void *dest, const void *src, size_t num)
{
    unsigned char *dest_bytes      = (unsigned char *)dest;
    const unsigned char *src_bytes = (const unsigned char *)src;

    /*
     * Optional word path: faster for aligned bulk copies,
     * but kept out to save memory (for now).
     */
    // if (num >= 4U && (((uintptr_t)dest_bytes | (uintptr_t)src_bytes) & 3U) == 0U) {
    //     uint32_t *dest_words = (uint32_t *)(void *)dest_bytes;
    //     const uint32_t *src_words = (const uint32_t *)(const void *)src_bytes;
    //     while (num >= 4U) {
    //         *dest_words++ = *src_words++;
    //         num -= 4U;
    //     }
    //     dest_bytes = (unsigned char *)dest_words;
    //     src_bytes = (const unsigned char *)src_words;
    // }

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

    /*
     * Optional word path: replicate byte into a word and store 4 B at
     * a time when ptr is aligned. Kept out to save memory (for now).
     */
    // if (num >= 4U && ((uintptr_t)ptr_bytes & 3U) == 0U) {
    //     uint32_t word = (uint32_t)byte * 0x01010101U;
    //     uint32_t *ptr_words = (uint32_t *)(void *)ptr_bytes;
    //     while (num >= 4U) {
    //         *ptr_words++ = word;
    //         num -= 4U;
    //     }
    //     ptr_bytes = (unsigned char *)ptr_words;
    // }

    while (num != 0U) {
        *ptr_bytes++ = byte;
        num--;
    }

    return ptr;
}
