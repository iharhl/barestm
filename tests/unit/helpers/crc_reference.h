#ifndef CRC_REFERENCE_H
#define CRC_REFERENCE_H

#include <stddef.h>
#include <stdint.h>

/*
 * Host-side reference implementation of the CRC-32 computed by the
 * STM32C0 hardware CRC peripheral.
 *
 * Algorithm: CRC-32/MPEG2 (polynomial 0x04C11DB7, init 0xFFFFFFFF,
 * no input/output reversal, no final XOR), but processed 32-bit-word
 * wise: input bytes are grouped into little-endian words and each word
 * is fed MSB-first, exactly like the hardware unit (see the note in
 * device/stm32c011xx/stm32c011xx.h).
 *
 * Same as crc32_stm32() in tools/crc.py but written in C.
 * crc_calculate() is the same function under the production driver name
 * so host-compiled fw_verify.c can link without drivers/crc.c.
 */

#define CRC_POLY      0x04C11DB7U
#define CRC_TOP_BIT   0x80000000U
#define CRC_BIT_COUNT 32U

uint32_t crc_reference_stm32(const uint8_t *data, size_t byte_count);
uint32_t crc_calculate(const uint8_t *data, size_t byte_count);

#endif /* CRC_REFERENCE_H */
