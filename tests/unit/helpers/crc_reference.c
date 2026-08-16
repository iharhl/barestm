#include "crc_reference.h"

/* CRC-32/MPEG2 generator polynomial (reversed form, MSB-first). */
#define CRC_POLY 0x04C11DB7U

/*
 * Fold one little-endian 32-bit word into the running CRC:
 * xor the word, then shift the polynomial divisor through all 32 bits
 * (MSB first, no reversal - matches the STM32 CRC peripheral with
 * default register settings).
 */
static uint32_t crc_fold_word(uint32_t crc, uint32_t word)
{
    uint32_t bit;

    crc ^= word;
    for (bit = 0U; bit < 32U; bit++) {
        if (crc & 0x80000000U) {
            crc = (crc << 1) ^ CRC_POLY;
        } else {
            crc <<= 1;
        }
    }
    return crc;
}

uint32_t crc_reference_stm32(const uint8_t *data, size_t byte_count)
{
    uint32_t crc = 0xFFFFFFFFU;
    size_t i;

    /* Complete 32-bit words. */
    for (i = 0U; i + 4U <= byte_count; i += 4U) {
        uint32_t word = ((uint32_t)data[i]) | (((uint32_t)data[i + 1]) << 8) |
                        (((uint32_t)data[i + 2]) << 16) |
                        (((uint32_t)data[i + 3]) << 24);
        crc           = crc_fold_word(crc, word);
    }

    /* Trailing 1-3 bytes, placed LSB-first into a zero-padded word. */
    if (i < byte_count) {
        uint32_t word  = 0U;
        uint32_t shift = 0U;
        while (i < byte_count) {
            word |= (uint32_t)data[i] << shift;
            i++;
            shift += 8U;
        }
        crc = crc_fold_word(crc, word);
    }

    return crc;
}

uint32_t crc_calculate(const uint8_t *data, size_t byte_count)
{
    return crc_reference_stm32(data, byte_count);
}
