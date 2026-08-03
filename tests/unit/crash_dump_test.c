#include "unity.h"

#include <stdint.h>
#include <string.h>

#include "crash_dump.h"

/*
 * Unit tests for the crash-dump record format (common/crash_dump.h).
 *
 * The capture entry points (common/crash_dump.c) are ARM assembly and
 * register-mapped, so only the pure format helpers are tested here.
 */

static uint32_t test_frame[8];

static void make_frame(void)
{
    unsigned int i;

    for (i = 0; i < 8; i++) {
        test_frame[i] = 0x1000U + i;
    }
}

void setUp(void)
{
    make_frame();
}

void tearDown(void)
{
}

void test_filled_dump_is_valid(void)
{
    crash_dump_t d;

    crash_dump_fill(&d, test_frame, 0xFFFFFFF9U, CRASH_FAULT_HARDFAULT,
                    0x20000040U);
    TEST_ASSERT_TRUE(crash_dump_valid(&d));
}

void test_zeroed_region_rejected(void)
{
    crash_dump_t d;

    memset(&d, 0, sizeof(d));
    TEST_ASSERT_FALSE(crash_dump_valid(&d));
}

void test_erased_region_rejected(void)
{
    crash_dump_t d;

    memset(&d, 0xFF, sizeof(d));
    TEST_ASSERT_FALSE(crash_dump_valid(&d));
}

void test_wrong_version_rejected(void)
{
    crash_dump_t d;

    crash_dump_fill(&d, test_frame, 0xFFFFFFF9U, CRASH_FAULT_NMI, 0u);
    d.version += 1u;
    TEST_ASSERT_FALSE(crash_dump_valid(&d));
}

void test_fields_are_stored(void)
{
    crash_dump_t d;
    unsigned int i;

    crash_dump_fill(&d, test_frame, 0xFFFFFFFDU, CRASH_FAULT_NMI,
                    0x20000080U);

    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_MAGIC, d.magic);
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_VERSION, d.version);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_NMI, d.fault_type);
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFDU, d.exc_return);
    TEST_ASSERT_EQUAL_UINT32(0x20000080U, d.fault_sp);
    for (i = 0; i < 8; i++) {
        TEST_ASSERT_EQUAL_UINT32(0x1000U + i, d.frame[i]);
    }
}

void test_dump_fits_reserved_region(void)
{
    TEST_ASSERT_TRUE_MESSAGE(sizeof(crash_dump_t) <= CRASH_DUMP_SIZE,
                             "crash_dump_t exceeds CRASH_DUMP_SIZE");
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_filled_dump_is_valid);
    RUN_TEST(test_zeroed_region_rejected);
    RUN_TEST(test_erased_region_rejected);
    RUN_TEST(test_wrong_version_rejected);
    RUN_TEST(test_fields_are_stored);
    RUN_TEST(test_dump_fits_reserved_region);
    return UNITY_END();
}
