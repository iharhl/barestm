#include "unity.h"

#include <stdint.h>
#include <string.h>

#include "fw_footer.h"

/*
 * Unit tests for bootloader/fw_verify.c.
 *
 * The production source file is compiled for the host.
 * These are redirected at compile time:
 *   1. FW_BASE / FW_FOOTER - instead of flash addresses they point into
 *      a RAM buffer that simulates the 28 KB firmware flash region.
 *   2. crc_calculate() - host software implementation of the hardware
 *      CRC peripheral driver.
 */

/* Simulated 28 KB firmware flash region. */
static uint8_t test_flash[FW_SIZE];

/* Redirect the firmware-region macros from flash addresses to the RAM
   buffer above. */
#undef FW_BASE
#undef FW_FOOTER
#define FW_BASE   ((uintptr_t)test_flash)
#define FW_FOOTER (FW_BASE + FW_SIZE - FW_FOOTER_SIZE)

/* Host stand-in for the hardware CRC driver. */
#include "crc_reference.h"

uint32_t crc_calculate(const uint8_t *data, size_t byte_count)
{
    return crc_reference_stm32(data, byte_count);
}

/* Unit under test included here so the macros above take effect.
   Resolved via -I${PROJECT_ROOT}/bootloader from tests/CMakeLists.txt. */
#include "fw_verify.c"

/* ------------------------------------------------------------------ */
/*  Helpers                                                           */
/* ------------------------------------------------------------------ */

static fw_footer_t *footer_ptr(void)
{
    return (fw_footer_t *)(test_flash + FW_SIZE - FW_FOOTER_SIZE);
}

static void install_footer(uint32_t magic, uint32_t size, uint32_t crc)
{
    fw_footer_t *footer = footer_ptr();

    footer->magic      = magic;
    footer->image_size = size;
    footer->image_crc  = crc;
    memcpy(footer->version, FW_VERSION, sizeof FW_VERSION);
}

static void fill_payload(size_t size)
{
    size_t i;

    for (i = 0; i < size; i++) {
        test_flash[i] = (uint8_t)(i * 7u + 3u);
    }
}

/* Install a sane vector table: MSP after the crash-dump region, reset
   handler at the first Thumb instruction after the complete table. */
static void install_isr_vector(void)
{
    memset(test_flash, 0, FW_VECTOR_TABLE_SIZE);
    *(uint32_t *)(void *)(test_flash + 0) = SRAM_BASE + SRAM_SIZE;
    *(uint32_t *)(void *)(test_flash + 4) =
        (uint32_t)(uintptr_t)(test_flash + FW_VECTOR_TABLE_SIZE) | 1u;
}

static void install_valid_image(size_t size)
{
    fill_payload(size);
    install_isr_vector();
    install_footer(FW_MAGIC, (uint32_t)size,
                   crc_reference_stm32(test_flash, size));
}

static fw_status_t verify_image(void)
{
    fw_handoff_t handoff;

    return fw_verify(&handoff);
}

/* Overwrite one vector table word and refresh the footer CRC so the
   vector check under test is the only thing that can fail. */
static void set_vector_word(unsigned index, uint32_t value)
{
    fw_footer_t *footer = footer_ptr();

    *(uint32_t *)(void *)(test_flash + 4 * (size_t)index) = value;
    footer->image_crc = crc_reference_stm32(test_flash, footer->image_size);
}

void setUp(void)
{
    /* Simulate erased flash. */
    memset(test_flash, 0xFF, sizeof(test_flash));
}

void tearDown(void) {}

/* ------------------------------------------------------------------ */
/*  Tests                                                             */
/* ------------------------------------------------------------------ */

void test_null_handoff_rejected(void)
{
    TEST_ASSERT_EQUAL_INT(FW_ERR_ARG, fw_verify(0));
}

void test_erased_flash_rejected(void)
{
    TEST_ASSERT_EQUAL_INT(FW_ERR_MAGIC, verify_image());
}

void test_valid_image_accepted(void)
{
    install_valid_image(256);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

void test_valid_image_populates_handoff(void)
{
    fw_handoff_t handoff;

    install_valid_image(256);
    TEST_ASSERT_EQUAL_INT(FW_OK, fw_verify(&handoff));
    TEST_ASSERT_EQUAL_UINT32(SRAM_BASE + SRAM_SIZE, handoff.initial_msp);
    TEST_ASSERT_EQUAL_UINT32(
        (uint32_t)(uintptr_t)(test_flash + FW_VECTOR_TABLE_SIZE) | 1U,
        handoff.reset_handler);
}

void test_valid_image_minimum_size_accepted(void)
{
    install_valid_image(FW_MIN_IMAGE_SIZE);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

void test_valid_image_maximum_size_accepted(void)
{
    install_valid_image(FW_IMAGE_MAX);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

/* Exercise trailing image lengths just beyond the minimum vector/code size. */
void test_valid_image_all_trailing_word_sizes_accepted(void)
{
    size_t size;

    for (size = FW_MIN_IMAGE_SIZE; size <= FW_MIN_IMAGE_SIZE + 55U; size++) {
        install_valid_image(size);
        TEST_ASSERT_EQUAL_INT_MESSAGE(FW_OK, verify_image(),
                                      "size not accepted");
    }
}

void test_wrong_magic_rejected(void)
{
    install_valid_image(256);
    footer_ptr()->magic ^= 1u;
    TEST_ASSERT_EQUAL_INT(FW_ERR_MAGIC, verify_image());
}

void test_zero_size_rejected(void)
{
    install_footer(FW_MAGIC, 0, 0);
    TEST_ASSERT_EQUAL_INT(FW_ERR_SIZE, verify_image());
}

void test_oversized_image_rejected(void)
{
    install_footer(FW_MAGIC, FW_IMAGE_MAX + 1, 0);
    TEST_ASSERT_EQUAL_INT(FW_ERR_SIZE, verify_image());
}

void test_crc_mismatch_rejected(void)
{
    install_valid_image(256);
    footer_ptr()->image_crc ^= 1u;
    TEST_ASSERT_EQUAL_INT(FW_ERR_CRC, verify_image());
}

void test_corrupted_payload_rejected(void)
{
    install_valid_image(256);
    /* Flip a payload byte after the vector table so IVT still passes and
       CRC is the check that fails. */
    test_flash[FW_VECTOR_TABLE_SIZE] ^= 0xFF;
    TEST_ASSERT_EQUAL_INT(FW_ERR_CRC, verify_image());
}

/* Bytes past image_size (the 0xFF padding) must not affect the CRC. */
void test_padding_after_image_ignored(void)
{
    install_valid_image(256);
    memset(test_flash + 256, 0x00, 64);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

/* --- Vector table validation ---------------------------------------- */

void test_image_smaller_than_vector_table_rejected(void)
{
    install_valid_image(FW_MIN_IMAGE_SIZE);
    footer_ptr()->image_size = FW_VECTOR_TABLE_SIZE - 1U;
    footer_ptr()->image_crc =
        crc_reference_stm32(test_flash, footer_ptr()->image_size);
    TEST_ASSERT_EQUAL_INT(FW_ERR_SIZE, verify_image());
}

void test_msp_below_sram_rejected(void)
{
    install_valid_image(256);
    set_vector_word(0, CRASH_DUMP_END - 4U);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_msp_above_sram_rejected(void)
{
    install_valid_image(256);
    set_vector_word(0, SRAM_BASE + SRAM_SIZE + 4);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_msp_unaligned_rejected(void)
{
    install_valid_image(256);
    set_vector_word(0, SRAM_BASE + SRAM_SIZE - 4U);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_msp_at_dump_end_rejected(void)
{
    install_valid_image(256);
    set_vector_word(0, CRASH_DUMP_END);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_msp_at_min_stack_accepted(void)
{
    install_valid_image(256);
    set_vector_word(0, CRASH_DUMP_END + FW_MIN_STACK_BYTES);
    TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
}

void test_reset_not_thumb_rejected(void)
{
    install_valid_image(256);
    set_vector_word(1, (uint32_t)(uintptr_t)(test_flash + 8));
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_reset_outside_image_rejected(void)
{
    install_valid_image(256);
    set_vector_word(1, (uint32_t)(uintptr_t)(test_flash + FW_SIZE + 4) | 1u);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_reset_at_last_payload_byte_rejected(void)
{
    size_t image_size = FW_MIN_IMAGE_SIZE + 1U;

    install_valid_image(image_size);
    set_vector_word(1,
                    (uint32_t)(uintptr_t)(test_flash + image_size - 1U) | 1U);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_non_thumb_handler_rejected(void)
{
    install_valid_image(256);
    set_vector_word(16,
                    (uint32_t)(uintptr_t)(test_flash + FW_VECTOR_TABLE_SIZE));
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

void test_handler_outside_image_rejected(void)
{
    install_valid_image(256);
    set_vector_word(16, (uint32_t)(uintptr_t)(test_flash + FW_SIZE + 4) | 1u);
    TEST_ASSERT_EQUAL_INT(FW_ERR_IVT, verify_image());
}

/* --- Footer version -------------------------------------------------- */

/* TODO: decide policy / remove */

// void test_version_higher_than_minimum_accepted(void)
// {
//     install_valid_image(256);
//     memcpy(footer_ptr()->version, "4.2.1", sizeof "4.2.1");
//     TEST_ASSERT_EQUAL_INT(FW_OK, verify_image());
// }

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_null_handoff_rejected);
    RUN_TEST(test_erased_flash_rejected);
    RUN_TEST(test_valid_image_accepted);
    RUN_TEST(test_valid_image_populates_handoff);
    RUN_TEST(test_valid_image_minimum_size_accepted);
    RUN_TEST(test_valid_image_maximum_size_accepted);
    RUN_TEST(test_valid_image_all_trailing_word_sizes_accepted);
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
    RUN_TEST(test_msp_at_dump_end_rejected);
    RUN_TEST(test_msp_at_min_stack_accepted);
    RUN_TEST(test_reset_not_thumb_rejected);
    RUN_TEST(test_reset_outside_image_rejected);
    RUN_TEST(test_reset_at_last_payload_byte_rejected);
    RUN_TEST(test_non_thumb_handler_rejected);
    RUN_TEST(test_handler_outside_image_rejected);
    // RUN_TEST(test_version_higher_than_minimum_accepted);
    return UNITY_END();
}
