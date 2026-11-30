#include "unity.h"

#include <stdint.h>
#include <string.h>

#include "fw_footer.h"
#include "flash.h"

/*
 * Unit tests for bootloader/verify.c.
 *
 * The production source file is compiled for the host.
 * These are redirected at compile time:
 *   1. FW_BASE / FW_FOOTER_BASE - instead of flash addresses they point into
 *      a RAM buffer that simulates the 28 KB firmware flash region.
 *   2. crc_calculate() comes from crc_reference.c (host stand-in for
 *      the hardware CRC driver).
 */

/* Simulated 28 KB firmware flash region. */
static uint8_t test_flash[FW_SIZE];

/*
 * Redirect the firmware-region macros from flash addresses to the RAM
 * buffer above.
 */
#undef FW_BASE
#undef FW_FOOTER_BASE
#define FW_BASE        ((uintptr_t)test_flash)
#define FW_FOOTER_BASE (FW_BASE + FW_SIZE - FW_FOOTER_SIZE)

#include "crc_reference.h"

/*
 * Unit under test included here so the macros above take effect.
 * Resolved via -I${PROJECT_ROOT}/bootloader from tests/CMakeLists.txt.
 */
#include "verify.c"

#include "fw_image.h"

/* Run fw_verify on the fake flash and return its status. */
static fw_status_t verify_image(void)
{
    fw_handoff_t handoff;

    return fw_verify(&handoff);
}

void setUp(void)
{
    /* Simulate erased flash. */
    memset(test_flash, FLASH_ERASED_BYTE, sizeof(test_flash));
}

void tearDown(void) {}

/* ------------------------------------------------------------------ */
/*  Tests                                                             */
/* ------------------------------------------------------------------ */

void test_null_handoff_rejected(void)
{
    TEST_ASSERT_EQUAL_INT(FW_ERR_ARG_NULL, fw_verify(0));
}

void test_erased_flash_rejected(void)
{
    TEST_ASSERT_EQUAL_INT(FW_ERR_MAGIC, verify_image());
}

void test_valid_image_populates_handoff(void)
{
    fw_handoff_t handoff;

    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    TEST_ASSERT_EQUAL_INT(FW_OK, fw_verify(&handoff));
    TEST_ASSERT_EQUAL_UINT32(SRAM_BASE + SRAM_SIZE, handoff.initial_msp);
    TEST_ASSERT_EQUAL_UINT32(
        (uint32_t)(uintptr_t)(test_flash + STM32_VECTOR_TABLE_SIZE) | 1U,
        handoff.reset_handler);
}

void test_valid_image_minimum_size_accepted(void)
{
    fw_image_install_valid(test_flash, FW_IMAGE_MIN_SIZE,
                           FW_IMAGE_TEST_VERSION);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

void test_valid_image_maximum_size_accepted(void)
{
    fw_image_install_valid(test_flash, FW_IMAGE_MAX_SIZE,
                           FW_IMAGE_TEST_VERSION);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

/* CRC remainder is 1-3 extra bytes past the word-aligned minimum. */
void test_valid_image_crc_remainder_sizes_accepted(void)
{
    for (size_t extra = 1U; extra < 4U; extra++) {
        fw_image_install_valid(test_flash, FW_IMAGE_MIN_SIZE + extra,
                               FW_IMAGE_TEST_VERSION);
        TEST_ASSERT_EQUAL_INT_MESSAGE(FW_OK, verify_image(),
                                      "size not accepted");
    }
}

void test_wrong_magic_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_footer(test_flash)->magic ^= 1u;
    TEST_ASSERT_EQUAL_INT(FW_ERR_MAGIC, verify_image());
}

void test_zero_size_rejected(void)
{
    fw_image_write_footer(test_flash, FW_MAGIC, 0, 0, FW_IMAGE_TEST_VERSION);
    TEST_ASSERT_EQUAL_INT(FW_ERR_SIZE, verify_image());
}

void test_oversized_image_rejected(void)
{
    fw_image_write_footer(test_flash, FW_MAGIC, FW_IMAGE_MAX_SIZE + 1, 0,
                          FW_IMAGE_TEST_VERSION);
    TEST_ASSERT_EQUAL_INT(FW_ERR_SIZE, verify_image());
}

void test_crc_mismatch_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_footer(test_flash)->image_crc ^= 1u;
    TEST_ASSERT_EQUAL_INT(FW_ERR_CRC, verify_image());
}

void test_corrupted_payload_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    /*
     * Flip a payload byte after the vector table so IVT still passes and
     * CRC is the check that fails.
     */
    test_flash[STM32_VECTOR_TABLE_SIZE] ^= 0xFF;
    TEST_ASSERT_EQUAL_INT(FW_ERR_CRC, verify_image());
}

/* Bytes past image_size (the 0xFF padding) must not affect the CRC. */
void test_padding_after_image_ignored(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    memset(test_flash + 256, 0x00, 64);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

/* --- Vector table validation ---------------------------------------- */

void test_image_smaller_than_vector_table_rejected(void)
{
    fw_footer_t *footer = fw_image_footer(test_flash);

    fw_image_install_valid(test_flash, FW_IMAGE_MIN_SIZE,
                           FW_IMAGE_TEST_VERSION);
    footer->image_size = STM32_VECTOR_TABLE_SIZE - 1U;
    footer->image_crc  = crc_reference_stm32(test_flash, footer->image_size);
    TEST_ASSERT_EQUAL_INT(FW_ERR_SIZE, verify_image());
}

void test_msp_below_sram_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 0, BOOTDATA_END - 4U);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_msp_above_sram_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 0, SRAM_BASE + SRAM_SIZE + 4);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_msp_unaligned_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 0, SRAM_BASE + SRAM_SIZE - 4U);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_msp_at_bootdata_end_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 0, BOOTDATA_END);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_msp_at_min_stack_accepted(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 0, BOOTDATA_END + FW_MIN_STACK_SIZE);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

void test_reset_not_thumb_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 1, (uint32_t)(uintptr_t)(test_flash + 8));
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_reset_outside_image_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 1,
                        (uint32_t)(uintptr_t)(test_flash + FW_SIZE + 4) | 1u);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_reset_at_last_payload_byte_rejected(void)
{
    size_t image_size = FW_IMAGE_MIN_SIZE + 1U;

    fw_image_install_valid(test_flash, image_size, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 1,
                        (uint32_t)(uintptr_t)(test_flash + image_size - 1U) |
                            1U);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_non_thumb_handler_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(
        test_flash, 16,
        (uint32_t)(uintptr_t)(test_flash + STM32_VECTOR_TABLE_SIZE));
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_handler_outside_image_rejected(void)
{
    fw_image_install_valid(test_flash, 256, FW_IMAGE_TEST_VERSION);
    fw_image_set_vector(test_flash, 16,
                        (uint32_t)(uintptr_t)(test_flash + FW_SIZE + 4) | 1u);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_null_handoff_rejected);
    RUN_TEST(test_erased_flash_rejected);
    RUN_TEST(test_valid_image_populates_handoff);
    RUN_TEST(test_valid_image_minimum_size_accepted);
    RUN_TEST(test_valid_image_maximum_size_accepted);
    RUN_TEST(test_valid_image_crc_remainder_sizes_accepted);
    RUN_TEST(test_wrong_magic_rejected);
    RUN_TEST(test_zero_size_rejected);
    RUN_TEST(test_oversized_image_rejected);
    RUN_TEST(test_crc_mismatch_rejected);
    RUN_TEST(test_corrupted_payload_rejected);
    RUN_TEST(test_padding_after_image_ignored);
    RUN_TEST(test_image_smaller_than_vector_table_rejected);
    RUN_TEST(test_msp_below_sram_rejected);
    RUN_TEST(test_msp_above_sram_rejected);
    RUN_TEST(test_msp_unaligned_rejected);
    RUN_TEST(test_msp_at_bootdata_end_rejected);
    RUN_TEST(test_msp_at_min_stack_accepted);
    RUN_TEST(test_reset_not_thumb_rejected);
    RUN_TEST(test_reset_outside_image_rejected);
    RUN_TEST(test_reset_at_last_payload_byte_rejected);
    RUN_TEST(test_non_thumb_handler_rejected);
    RUN_TEST(test_handler_outside_image_rejected);
    return UNITY_END();
}
