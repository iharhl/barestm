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

void test_magic_is_only_validity_marker(void)
{
    crash_dump_t d;

    memset(&d, 0, sizeof(d));
    d.magic = CRASH_DUMP_MAGIC;
    TEST_ASSERT_TRUE(crash_dump_valid(&d));
}

void test_invalid_frame_record_is_valid(void)
{
    crash_dump_t d;

    crash_dump_fill(&d, test_frame, 0xFFFFFFF9U, CRASH_FAULT_HARDFAULT,
                    0x00000004U);
    d.frame_status = CRASH_DUMP_FRAME_INVALID;
    TEST_ASSERT_TRUE(crash_dump_valid(&d));
}

void test_fields_are_stored(void)
{
    crash_dump_t d;
    unsigned int i;

    crash_dump_fill(&d, test_frame, 0xFFFFFFFDU, CRASH_FAULT_NMI,
                    0x20000080U);

    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_MAGIC, d.magic);
    TEST_ASSERT_EQUAL_UINT32(0U, d.timestamp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_NMI, d.fault_type);
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFDU, d.exc_return);
    TEST_ASSERT_EQUAL_UINT32(0x20000080U, d.fault_sp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_VALID, d.frame_status);
    TEST_ASSERT_EQUAL_UINT32(0U, d.reserved[0]);
    TEST_ASSERT_EQUAL_UINT32(0U, d.reserved[1]);
    for (i = 0; i < 8; i++) {
        TEST_ASSERT_EQUAL_UINT32(0x1000U + i, d.frame[i]);
    }
}

void test_dump_layout(void)
{
    TEST_ASSERT_EQUAL_UINT32(0U, offsetof(crash_dump_t, magic));
    TEST_ASSERT_EQUAL_UINT32(4U, offsetof(crash_dump_t, timestamp));
    TEST_ASSERT_EQUAL_UINT32(8U, offsetof(crash_dump_t, fault_type));
    TEST_ASSERT_EQUAL_UINT32(12U, offsetof(crash_dump_t, exc_return));
    TEST_ASSERT_EQUAL_UINT32(16U, offsetof(crash_dump_t, fault_sp));
    TEST_ASSERT_EQUAL_UINT32(20U, offsetof(crash_dump_t, frame));
    TEST_ASSERT_EQUAL_UINT32(52U, offsetof(crash_dump_t, frame_status));
    TEST_ASSERT_EQUAL_UINT32(56U, offsetof(crash_dump_t, reserved));
}

void test_dump_fits_reserved_region(void)
{
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_SIZE, sizeof(crash_dump_t));
}

void test_frame_address_boundaries(void)
{
    const uint32_t first = CRASH_DUMP_END;
    const uint32_t last = CRASH_DUMP_RAM_END - CRASH_DUMP_FRAME_SIZE;

    TEST_ASSERT_TRUE(crash_dump_frame_address_valid(first));
    TEST_ASSERT_TRUE(crash_dump_frame_address_valid(last));
    TEST_ASSERT_FALSE(crash_dump_frame_address_valid(first - 8U));
    TEST_ASSERT_FALSE(crash_dump_frame_address_valid(first + 4U));
    TEST_ASSERT_FALSE(crash_dump_frame_address_valid(last + 8U));
    TEST_ASSERT_FALSE(crash_dump_frame_address_valid(0xFFFFFFFFU));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_filled_dump_is_valid);
    RUN_TEST(test_zeroed_region_rejected);
    RUN_TEST(test_erased_region_rejected);
    RUN_TEST(test_magic_is_only_validity_marker);
    RUN_TEST(test_invalid_frame_record_is_valid);
    RUN_TEST(test_fields_are_stored);
    RUN_TEST(test_dump_layout);
    RUN_TEST(test_dump_fits_reserved_region);
    RUN_TEST(test_frame_address_boundaries);
    return UNITY_END();
}
