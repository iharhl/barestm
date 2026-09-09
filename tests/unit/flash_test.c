#include "unity.h"

#include <stdint.h>
#include <string.h>

/*
 * Host tests for drivers/flash.c.
 *
 * FLASH_KEYR / FLASH_SR / FLASH_CR are redirected onto fakes. FLASH_HOST_TEST
 * define makes the driver write flash_host_mem[] instead of MMIO.
 */

#include "device.h"

uint8_t flash_host_mem[FLASH_SIZE] = { 0 };
uint32_t flash_host_sr_or;

static uint32_t fake_keyr;
static uint32_t fake_sr;
static uint32_t fake_cr;

/* Redirect the flash registers macros. */
#undef FLASH_KEYR
#undef FLASH_SR
#undef FLASH_CR
#define FLASH_KEYR fake_keyr
#define FLASH_SR   fake_sr
#define FLASH_CR   fake_cr

/* Unit under test included here so the macros above take effect. */
#include "flash.c"

void setUp(void)
{
    memset(flash_host_mem, 0xA5, sizeof flash_host_mem);
    fake_keyr        = 0U;
    fake_sr          = 0U;
    fake_cr          = FLASH_CR_LOCK;
    flash_host_sr_or = 0U;
}

void tearDown(void) {}

void test_unlock_clears_lock(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_EQUAL_UINT32(0U, fake_cr & FLASH_CR_LOCK);
}

void test_erase_page_zero_clears_bootloader_page(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_page(0U));
    TEST_ASSERT_EACH_EQUAL_UINT8(FLASH_ERASED_BYTE, flash_host_mem,
                                 FLASH_PAGE_SIZE);
    TEST_ASSERT_EQUAL_UINT8(0xA5, flash_host_mem[FLASH_PAGE_SIZE]);
}

void test_erase_page_past_array_rejected(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_FALSE(flash_erase_page(FLASH_PAGE_COUNT));
}

void test_program_writes_flash_base(void)
{
    const uint8_t pattern[FLASH_PROGRAM_SIZE] = { 0x04, 0x03, 0x02, 0x01,
                                                  0x08, 0x07, 0x06, 0x05 };

    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_page(0U));
    TEST_ASSERT_TRUE(flash_program(FLASH_BASE, pattern));

    for (uint32_t i = 0U; i < FLASH_PROGRAM_SIZE; i++) {
        TEST_ASSERT_EQUAL_UINT8(pattern[i], flash_host_mem[i]);
    }
}

void test_program_unaligned_rejected(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_page(0U));
    TEST_ASSERT_FALSE(flash_program(FLASH_BASE + 4U, buf));
}

void test_program_past_flash_end_rejected(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_FALSE(flash_program(FLASH_BASE + FLASH_SIZE - 4U, buf));
}

void test_program_while_locked_rejected(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_FALSE(flash_program(FLASH_BASE, buf));
    TEST_ASSERT_EQUAL_UINT8(0xA5, flash_host_mem[0]);
}

void test_erase_while_locked_rejected(void)
{
    TEST_ASSERT_FALSE(flash_erase_page(0U));
    TEST_ASSERT_EQUAL_UINT8(0xA5, flash_host_mem[0]);
}

void test_program_sr_error_rejected(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_page(0U));
    flash_host_sr_or = FLASH_SR_PROGERR;
    TEST_ASSERT_FALSE(flash_program(FLASH_BASE, buf));
}

void test_erase_sr_error_rejected(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    flash_host_sr_or = FLASH_SR_PROGERR;
    TEST_ASSERT_FALSE(flash_erase_page(0U));
}

void test_program_busy_timeout(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_TRUE(flash_unlock());
    fake_sr = FLASH_SR_BSY1;
    TEST_ASSERT_FALSE(flash_program(FLASH_BASE, buf));
}

void test_erase_busy_timeout(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    fake_sr = FLASH_SR_BSY1;
    TEST_ASSERT_FALSE(flash_erase_page(0U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_unlock_clears_lock);
    RUN_TEST(test_erase_page_zero_clears_bootloader_page);
    RUN_TEST(test_erase_page_past_array_rejected);
    RUN_TEST(test_program_writes_flash_base);
    RUN_TEST(test_program_unaligned_rejected);
    RUN_TEST(test_program_past_flash_end_rejected);
    RUN_TEST(test_program_while_locked_rejected);
    RUN_TEST(test_erase_while_locked_rejected);
    RUN_TEST(test_program_sr_error_rejected);
    RUN_TEST(test_erase_sr_error_rejected);
    RUN_TEST(test_program_busy_timeout);
    RUN_TEST(test_erase_busy_timeout);
    return UNITY_END();
}
