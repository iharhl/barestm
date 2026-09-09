#ifndef CRC_H
#define CRC_H

#include <stddef.h>
#include <stdint.h>

/*
 * CRC-32 driver for the STM32C0 hardware CRC peripheral.
 *
 * Algorithm: CRC-32/MPEG2 (polynomial 0x04C11DB7, init 0xFFFFFFFF,
 * no input/output reversal, no final XOR).
 *
 * Partial end words (< 4 bytes) are placed LSB-first with zero
 * padding in the upper bytes.
 */

#define CRC_POLY        0x04C11DB7U
#define CRC_INIT_VALUE  0xFFFFFFFFU
#define CRC_TOP_BIT     0x80000000U
#define CRC_BIT_COUNT   32U

/*
 * Initialise the CRC peripheral.
 * Must be called once before crc_calculate().
 */
void crc_init(void);

/*
 * Compute CRC-32 over 'byte_count' bytes of 'data'.
 * Returns: the computed 32-bit CRC.
 */
uint32_t crc_calculate(const uint8_t *data, size_t byte_count);

#endif /* CRC_H */
