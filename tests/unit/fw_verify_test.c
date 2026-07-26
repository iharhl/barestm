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

    footer->magic = magic;
    footer->image_size = size;
    footer->image_crc = crc;
    memcpy(footer->version, FW_VERSION, sizeof FW_VERSION);
}

static void fill_payload(size_t size)
{
    size_t i;

    for (i = 0; i < size; i++) {
        test_flash[i] = (uint8_t)(i * 7u + 3u);
    }
}

/* Install a sane vector table: MSP inside SRAM, reset handler = Thumb
   pointer just past the table (inside the image). */
static void install_vectors(void)
{
    *(uint32_t *)(void *)(test_flash + 0) = SRAM_BASE + SRAM_SIZE;
    *(uint32_t *)(void *)(test_flash + 4) = (uint32_t)(uintptr_t)(test_flash + 8) | 1u;
}

static void install_valid_image(size_t size)
{
    fill_payload(size);
    install_vectors();
    install_footer(FW_MAGIC, (uint32_t)size, crc_reference_stm32(test_flash, size));
}

/* Overwrite one vector-table word and refresh the footer CRC so the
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

void tearDown(void)
{
}

/* ------------------------------------------------------------------ */
/*  Tests                                                             */
/* ------------------------------------------------------------------ */

void test_erased_flash_rejected(void)
{
    TEST_ASSERT_FALSE(fw_verify());
}

void test_valid_image_accepted(void)
{
    install_valid_image(256);
    TEST_ASSERT_TRUE(fw_verify());
}

void test_valid_image_minimum_size_accepted(void)
{
    /* Enough for the vector table (8B) + one code byte. */
    install_valid_image(9);
    TEST_ASSERT_TRUE(fw_verify());
}

void test_valid_image_maximum_size_accepted(void)
{
    install_valid_image(FW_IMAGE_MAX);
    TEST_ASSERT_TRUE(fw_verify());
}

/* Every length 9..64 exercises a trailing byte shape, all beyond the
   8-byte vector table minimum. */
void test_valid_image_all_trailing_word_sizes_accepted(void)
{
    size_t size;

    for (size = 9; size <= 64; size++) {
        install_valid_image(size);
        TEST_ASSERT_TRUE_MESSAGE(fw_verify(), "size not accepted");
    }
}

void test_wrong_magic_rejected(void)
{
    install_valid_image(256);
    footer_ptr()->magic ^= 1u;
    TEST_ASSERT_FALSE(fw_verify());
}

void test_zero_size_rejected(void)
{
    install_footer(FW_MAGIC, 0, 0);
    TEST_ASSERT_FALSE(fw_verify());
}

void test_oversized_image_rejected(void)
{
    install_footer(FW_MAGIC, FW_IMAGE_MAX + 1, 0);
    TEST_ASSERT_FALSE(fw_verify());
}

void test_crc_mismatch_rejected(void)
{
    install_valid_image(256);
    footer_ptr()->image_crc ^= 1u;
    TEST_ASSERT_FALSE(fw_verify());
}

void test_corrupted_payload_rejected(void)
{
    install_valid_image(256);
    test_flash[128] ^= 0xFF;
    TEST_ASSERT_FALSE(fw_verify());
}

/* Bytes past image_size (the 0xFF padding) must not affect the CRC. */
void test_padding_after_image_ignored(void)
{
    install_valid_image(256);
    memset(test_flash + 256, 0x00, 64);
    TEST_ASSERT_TRUE(fw_verify());
}

/* --- Vector table validation ---------------------------------------- */

void test_image_smaller_than_vector_table_rejected(void)
{
    install_valid_image(8);
    footer_ptr()->image_size = 4;
    footer_ptr()->image_crc = crc_reference_stm32(test_flash, 4);
    TEST_ASSERT_FALSE(fw_verify());
}

void test_msp_below_sram_rejected(void)
{
    install_valid_image(256);
    set_vector_word(0, SRAM_BASE - 4);
    TEST_ASSERT_FALSE(fw_verify());
}

void test_msp_above_sram_rejected(void)
{
    install_valid_image(256);
    set_vector_word(0, SRAM_BASE + SRAM_SIZE + 4);
    TEST_ASSERT_FALSE(fw_verify());
}

void test_reset_not_thumb_rejected(void)
{
    install_valid_image(256);
    set_vector_word(1, (uint32_t)(uintptr_t)(test_flash + 8));
    TEST_ASSERT_FALSE(fw_verify());
}

void test_reset_outside_image_rejected(void)
{
    install_valid_image(256);
    set_vector_word(1, (uint32_t)(uintptr_t)(test_flash + FW_SIZE + 4) | 1u);
    TEST_ASSERT_FALSE(fw_verify());
}

/* --- Footer version -------------------------------------------------- */

void test_version_higher_than_minimum_accepted(void)
{
    install_valid_image(256);
    memcpy(footer_ptr()->version, "4.2.1", sizeof "4.2.1");
    TEST_ASSERT_TRUE(fw_verify());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_erased_flash_rejected);
    RUN_TEST(test_valid_image_accepted);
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
    RUN_TEST(test_reset_not_thumb_rejected);
    RUN_TEST(test_reset_outside_image_rejected);
    RUN_TEST(test_version_higher_than_minimum_accepted);
    return UNITY_END();
}
