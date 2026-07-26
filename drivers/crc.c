#include "stm32c011xx.h"
#include "crc.h"


void crc_init(void)
{
    CRC_INIT = 0xFFFFFFFFU;
    CRC_CR   = CRC_CR_RESET;
}

uint32_t crc_calculate(const uint8_t *data, size_t byte_count)
{
    size_t i;

    /* Reset the CRC unit to its initial value so that each call computes
       a fresh CRC independent of previous calls. */
    CRC_CR = CRC_CR_RESET;

    /* Process complete 32-bit words. */
    for (i = 0; i + 4 <= byte_count; i += 4) {
        /* Little-endian word: data[i] is LSB, data[i+3] is MSB. */
        uint32_t word = ((uint32_t)data[i])       |
                        (((uint32_t)data[i + 1]) << 8)  |
                        (((uint32_t)data[i + 2]) << 16) |
                        (((uint32_t)data[i + 3]) << 24);
        CRC_DR = word;
    }

    /* Handle the trailing 1-3 bytes (if any) by placing them LSB-first
       into a zero-padded word.  This produces the same CRC as if the
       input had been padded to 4 bytes. */
    if (i < byte_count) {
        uint32_t word = 0;
        uint32_t shift = 0;
        while (i < byte_count) {
            word |= (uint32_t)data[i] << shift;
            i++;
            shift += 8;
        }
        CRC_DR = word;
    }

    /* Read the final CRC value from the data register. */
    return CRC_DR;
}
