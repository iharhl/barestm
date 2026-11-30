#ifndef CRC_KNOWN_ANSWERS_H
#define CRC_KNOWN_ANSWERS_H

#include <stddef.h>
#include <stdint.h>

/*
 * Known-answer inputs for the STM32 CRC-32/MPEG2 algorithm.
 *
 * Used by tests/unit/crc_contract_test.c against crc_reference.c.
 * Must stay in sync with tests/integration/test_crc_contract.py (pytest).
 * Test data only - not linked into any target image.
 */

typedef struct {
    const uint8_t *data;
    size_t len;
    uint32_t expected;
} crc_known_answer_t;

static const crc_known_answer_t CRC_KNOWN_ANSWERS[] = {
    { (const uint8_t *)"", 0, 0xFFFFFFFFU },
    { (const uint8_t *)"\x00", 1, 0xC704DD7BU },
    { (const uint8_t *)"\x01\x02\x03\x04", 4, 0x1DABE74FU },
    { (const uint8_t *)"123456789", 9, 0xAFF19057U },
};

#define CRC_KNOWN_ANSWER_COUNT \
    (sizeof(CRC_KNOWN_ANSWERS) / sizeof(CRC_KNOWN_ANSWERS[0]))

#endif /* CRC_KNOWN_ANSWERS_H */
