#include "unity.h"

#include <stdint.h>
#include <string.h>

/*
 * Host tests for drivers/flash.c.
 *
 * FLASH_KEYR / FLASH_SR / FLASH_CR are redirected onto fakes. FLASH_HOST_TEST
 * define makes the driver write flash_host_mem[] instead of MMIO.
 */

#include "stm32c011xx.h"

uint8_t flash_host_mem[FLASH_SIZE];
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

void test_erase_fw_clears_fw_pages_only(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_fw());

    TEST_ASSERT_EACH_EQUAL_UINT8(0xA5, flash_host_mem, BL_SIZE);
    TEST_ASSERT_EACH_EQUAL_UINT8(0xFF, flash_host_mem + BL_SIZE, FW_SIZE);
}

void test_program_dword_writes_fw_slot(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_fw());
    TEST_ASSERT_TRUE(flash_program_dword(FW_BASE, 0x01020304U, 0x05060708U));

    TEST_ASSERT_EQUAL_UINT32(0x01020304U,
                             *(uint32_t *)(void *)(flash_host_mem + BL_SIZE));
    TEST_ASSERT_EQUAL_UINT32(
        0x05060708U, *(uint32_t *)(void *)(flash_host_mem + BL_SIZE + 4U));
}

void test_program_bootloader_region_rejected(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_FALSE(flash_program_dword(BL_BASE, 1U, 2U));
    TEST_ASSERT_EQUAL_UINT8(0xA5, flash_host_mem[0]);
}

void test_program_unaligned_rejected(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_fw());
    TEST_ASSERT_FALSE(flash_program_dword(FW_BASE + 4U, 1U, 2U));
}

void test_program_past_fw_end_rejected(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_FALSE(flash_program_dword(FW_BASE + FW_SIZE - 4U, 1U, 2U));
}

void test_program_while_locked_rejected(void)
{
    TEST_ASSERT_FALSE(flash_program_dword(FW_BASE, 1U, 2U));
    TEST_ASSERT_EQUAL_UINT8(0xA5, flash_host_mem[BL_SIZE]);
}

void test_erase_while_locked_rejected(void)
{
    TEST_ASSERT_FALSE(flash_erase_fw());
    TEST_ASSERT_EQUAL_UINT8(0xA5, flash_host_mem[BL_SIZE]);
}

void test_program_sr_error_rejected(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_fw());
    flash_host_sr_or = FLASH_SR_PROGERR;
    TEST_ASSERT_FALSE(flash_program_dword(FW_BASE, 1U, 2U));
}

void test_erase_sr_error_rejected(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    flash_host_sr_or = FLASH_SR_PROGERR;
    TEST_ASSERT_FALSE(flash_erase_fw());
}

void test_program_busy_timeout(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    fake_sr = FLASH_SR_BSY1;
    TEST_ASSERT_FALSE(flash_program_dword(FW_BASE, 1U, 2U));
}

void test_erase_busy_timeout(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    fake_sr = FLASH_SR_BSY1;
    TEST_ASSERT_FALSE(flash_erase_fw());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_unlock_clears_lock);
    RUN_TEST(test_erase_fw_clears_fw_pages_only);
    RUN_TEST(test_program_dword_writes_fw_slot);
    RUN_TEST(test_program_bootloader_region_rejected);
    RUN_TEST(test_program_unaligned_rejected);
    RUN_TEST(test_program_past_fw_end_rejected);
    RUN_TEST(test_program_while_locked_rejected);
    RUN_TEST(test_erase_while_locked_rejected);
    RUN_TEST(test_program_sr_error_rejected);
    RUN_TEST(test_erase_sr_error_rejected);
    RUN_TEST(test_program_busy_timeout);
    RUN_TEST(test_erase_busy_timeout);
    return UNITY_END();
}
