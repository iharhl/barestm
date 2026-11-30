#include "compiler.h"
#include "device.h"
#include "crc.h"

/*
 * uint32_t for reading a byte buffer one word at a time.
 *
 * C does not allow reading a uint8_t array through a plain uint32_t pointer,
 * and the optimizer may then reorder the loads. may_alias lifts that rule
 * for this type.
 */
typedef uint32_t ATTR_MAY_ALIAS crc_word_t;

void crc_init(void)
{
    CRC_INIT = CRC_INIT_VALUE;
    CRC_CR   = CRC_CR_RESET;
}

uint32_t crc_calculate(const uint8_t *data, size_t byte_count)
{
    size_t i = 0U;

    /*
     * Reset the CRC unit to its initial value so that each call computes
     * a fresh CRC independent of previous calls.
     */
    CRC_CR = CRC_CR_RESET;

    /* Process complete 32-bit words, little-endian: data[i] is the LSB. */
    if (((uintptr_t)data & 3U) == 0U) {
        /* Cast via void* to prevent compiler warnings. */
        const crc_word_t *words = (const crc_word_t *)(const void *)data;

        for (; i + 4U <= byte_count; i += 4U) {
            CRC_DR = *words++;
        }
    } else {
        /* ARMv6-M faults on unaligned word loads: assemble from bytes. */
        for (; i + 4U <= byte_count; i += 4U) {
            CRC_DR = (uint32_t)data[i] | ((uint32_t)data[i + 1] << 8) |
                     ((uint32_t)data[i + 2] << 16) |
                     ((uint32_t)data[i + 3] << 24);
        }
    }

    /*
     * Handle the trailing 1-3 bytes (if any) by placing them LSB-first
     * into a zero-padded word.  This produces the same CRC as if the
     * input had been padded to 4 bytes.
     */
    if (i < byte_count) {
        uint32_t word  = 0U;
        uint32_t shift = 0U;
        while (i < byte_count) {
            word |= (uint32_t)data[i] << shift;
            i++;
            shift += 8U;
        }
        CRC_DR = word;
    }

    /* Read the final CRC value from the data register. */
    return CRC_DR;
}
