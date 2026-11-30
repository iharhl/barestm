#include "unity.h"

#include <stdint.h>
#include <string.h>

/*
 * Host tests for drivers/flash.c.
 *
 * FLASH_KEYR / FLASH_SR / FLASH_CR are redirected onto fake registers and
 * FLASH_WRITE_WORD onto fake_flash[]. Each register access first applies
 * the effect of the driver's previous writes, as the flash interface would:
 *   - KEY1 then KEY2 written to KEYR clears CR.LOCK
 *   - CR.STRT with CR.PER erases page CR.PNB, then clears STRT
 *   - SR bits written as 1 are cleared (write-1-to-clear)
 * The second word of a doubleword sets SR.EOP, but only while CR.EOPIE is
 * set, as on the C0. fake_sr_inject is OR'd into SR whenever an erase or
 * program completes.
 */

#include "device.h"

static uint8_t fake_flash[FLASH_SIZE];
static uint32_t fake_sr_inject;

static uint32_t fake_keyr;
static uint32_t fake_sr;    /* word the driver reads or writes */
static uint32_t fake_sr_hw; /* register state behind it */
static uint32_t fake_sr_out;
static uint32_t fake_cr;
static int fake_key_stage;

/* Apply the driver's last register writes to the fake flash controller. */
static void fake_sync(void)
{
    /*
     * A W1C write equal to the value last read is not detected; the
     * driver only writes all error bits + EOP, which never all read 1.
     */
    if (fake_sr != fake_sr_out) {
        fake_sr_hw &= ~fake_sr;
    }

    if (fake_keyr != 0U) {
        if (fake_keyr == FLASH_KEY1) {
            fake_key_stage = 1;
        } else if (fake_keyr == FLASH_KEY2 && fake_key_stage == 1) {
            fake_cr &= ~FLASH_CR_LOCK;
            fake_key_stage = 0;
        } else {
            fake_key_stage = 0;
        }
        fake_keyr = 0U;
    }

    if ((fake_cr & FLASH_CR_STRT) != 0U) {
        if ((fake_cr & FLASH_CR_PER) != 0U) {
            uint32_t page = (fake_cr & FLASH_CR_PNB) >> FLASH_CR_PNB_POS;

            memset(&fake_flash[page * FLASH_PAGE_SIZE], FLASH_ERASED_BYTE,
                   FLASH_PAGE_SIZE);
            fake_sr_hw |= fake_sr_inject;
        }
        fake_cr &= ~FLASH_CR_STRT;
    }

    fake_sr = fake_sr_out = fake_sr_hw;
}

/* Register access hook: sync the fake controller, then return reg. */
static uint32_t *fake_reg(uint32_t *reg)
{
    fake_sync();
    return reg;
}

/* Word store hook: check PG is set and program the fake flash array. */
static void fake_write_word(uint32_t addr, uint32_t word)
{
    fake_sync();
    TEST_ASSERT_TRUE((fake_cr & FLASH_CR_PG) != 0U);
    memcpy(&fake_flash[addr - FLASH_BASE], &word, sizeof word);
    if ((addr % FLASH_PROGRAM_SIZE) != 0U) {
        fake_sr_hw |= fake_sr_inject;
        if ((fake_cr & FLASH_CR_EOPIE) != 0U) {
            fake_sr_hw |= FLASH_SR_EOP;
        }
    }
}

/* Redirect the flash registers macros. */
#undef FLASH_KEYR
#undef FLASH_SR
#undef FLASH_CR
#define FLASH_KEYR                   (*fake_reg(&fake_keyr))
#define FLASH_SR                     (*fake_reg(&fake_sr))
#define FLASH_CR                     (*fake_reg(&fake_cr))
#define FLASH_WRITE_WORD(addr, word) fake_write_word((addr), (word))

/* Unit under test included here so the macros above take effect. */
#include "flash.c"

void setUp(void)
{
    memset(fake_flash, 0xA5, sizeof fake_flash);
    fake_sr_inject = 0U;
    fake_keyr      = 0U;
    fake_sr        = 0U;
    fake_sr_hw     = 0U;
    fake_sr_out    = 0U;
    fake_cr        = FLASH_CR_LOCK;
    fake_key_stage = 0;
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
    TEST_ASSERT_EACH_EQUAL_UINT8(FLASH_ERASED_BYTE, fake_flash,
                                 FLASH_PAGE_SIZE);
    TEST_ASSERT_EQUAL_UINT8(0xA5, fake_flash[FLASH_PAGE_SIZE]);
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
        TEST_ASSERT_EQUAL_UINT8(pattern[i], fake_flash[i]);
    }
}

void test_program_drops_pg_and_eopie(void)
{
    const uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_page(0U));
    TEST_ASSERT_TRUE(flash_program(FLASH_BASE, buf));
    TEST_ASSERT_EQUAL_UINT32(0U, fake_cr & (FLASH_CR_PG | FLASH_CR_EOPIE));

    fake_sr_inject = FLASH_SR_PROGERR;
    TEST_ASSERT_FALSE(flash_program(FLASH_BASE + FLASH_PROGRAM_SIZE, buf));
    TEST_ASSERT_EQUAL_UINT32(0U, fake_cr & (FLASH_CR_PG | FLASH_CR_EOPIE));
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
    TEST_ASSERT_EQUAL_UINT8(0xA5, fake_flash[0]);
}

void test_erase_while_locked_rejected(void)
{
    TEST_ASSERT_FALSE(flash_erase_page(0U));
    TEST_ASSERT_EQUAL_UINT8(0xA5, fake_flash[0]);
}

void test_program_sr_error_rejected(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_page(0U));
    fake_sr_inject = FLASH_SR_PROGERR;
    TEST_ASSERT_FALSE(flash_program(FLASH_BASE, buf));
}

void test_erase_sr_error_rejected(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    fake_sr_inject = FLASH_SR_PROGERR;
    TEST_ASSERT_FALSE(flash_erase_page(0U));
}

void test_program_clears_stale_errors(void)
{
    const uint8_t buf[FLASH_PROGRAM_SIZE] = { 0x11, 0x22, 0x33, 0x44,
                                              0x55, 0x66, 0x77, 0x88 };

    TEST_ASSERT_TRUE(flash_unlock());
    TEST_ASSERT_TRUE(flash_erase_page(0U));
    /* Sticky error left by an earlier failed operation. */
    fake_sr_hw = FLASH_SR_PROGERR | FLASH_SR_EOP;
    TEST_ASSERT_TRUE(flash_program(FLASH_BASE, buf));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(buf, fake_flash, FLASH_PROGRAM_SIZE);
    TEST_ASSERT_EQUAL_UINT32(0U, fake_sr_hw);
}

void test_program_busy_timeout(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_TRUE(flash_unlock());
    fake_sr_hw = FLASH_SR_BSY1;
    TEST_ASSERT_FALSE(flash_program(FLASH_BASE, buf));
}

void test_erase_busy_timeout(void)
{
    TEST_ASSERT_TRUE(flash_unlock());
    fake_sr_hw = FLASH_SR_BSY1;
    TEST_ASSERT_FALSE(flash_erase_page(0U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_unlock_clears_lock);
    RUN_TEST(test_erase_page_zero_clears_bootloader_page);
    RUN_TEST(test_erase_page_past_array_rejected);
    RUN_TEST(test_program_writes_flash_base);
    RUN_TEST(test_program_drops_pg_and_eopie);
    RUN_TEST(test_program_unaligned_rejected);
    RUN_TEST(test_program_past_flash_end_rejected);
    RUN_TEST(test_program_while_locked_rejected);
    RUN_TEST(test_erase_while_locked_rejected);
    RUN_TEST(test_program_sr_error_rejected);
    RUN_TEST(test_erase_sr_error_rejected);
    RUN_TEST(test_program_clears_stale_errors);
    RUN_TEST(test_program_busy_timeout);
    RUN_TEST(test_erase_busy_timeout);
    return UNITY_END();
}
