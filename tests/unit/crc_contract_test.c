#include "unity.h"

#include <stdint.h>

#include "crc_reference.h"
#include "crc_known_answers.h"

void setUp(void) {}

void tearDown(void) {}

void test_crc_reference_known_answers(void)
{
    size_t i;

    for (i = 0; i < CRC_KNOWN_ANSWER_COUNT; i++) {
        uint32_t got = crc_reference_stm32(CRC_KNOWN_ANSWERS[i].data,
                                           CRC_KNOWN_ANSWERS[i].len);
        TEST_ASSERT_EQUAL_HEX32(CRC_KNOWN_ANSWERS[i].expected, got);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_crc_reference_known_answers);
    return UNITY_END();
}
