#include "unity.h"

#include <stdint.h>
#include <string.h>

/*
 * Host tests for bootloader/iap.c.
 *
 * USART is helpers/usart_host.c. Flash stubs and the simulated slot live
 * in helpers/iap_host.c. This file redirects FW_BASE / STK_* onto that
 * fixture, then compiles the production sources so those macros take effect.
 */

#include "iap_host.h"
#include "fw_image.h"
#include "usart_host.h"

#undef FW_BASE
#undef FW_FOOTER_BASE
#define FW_BASE        ((uintptr_t)iap_host.flash)
#define FW_FOOTER_BASE (FW_BASE + FW_SIZE - FW_FOOTER_SIZE)

#include "device.h"

#undef STK_CSR
#undef STK_RVR
#undef STK_CVR
#define STK_CSR iap_host.stk_csr
#define STK_RVR iap_host.stk_rvr
#define STK_CVR iap_host.stk_cvr

#include "iap.h"
#include "flash.h"
#include "verify.c"
#include "iap.c"

/* Assert the bootloader sent exactly NAK and status. */
static void assert_nak(fw_status_t status)
{
    const uint8_t expected[] = { IAP_NAK, (uint8_t)status };

    TEST_ASSERT_EQUAL_INT(2, (int)usart_host.tx_len);
    TEST_ASSERT_EQUAL_MEMORY(expected, usart_host.tx, sizeof(expected));
}

/* Assert the bootloader sent ACK, then NAK and status. */
static void assert_ack_then_nak(fw_status_t status)
{
    const uint8_t expected[] = { IAP_ACK, IAP_NAK, (uint8_t)status };

    TEST_ASSERT_EQUAL_INT(3, (int)usart_host.tx_len);
    TEST_ASSERT_EQUAL_MEMORY(expected, usart_host.tx, sizeof(expected));
}

/* Assert an update from installed to incoming_ver erases once and programs. */
static void assert_update_programs(const char *installed,
                                   const char *incoming_ver,
                                   bool slot_ok)
{
    fw_image_install_valid(iap_host.flash, 256, installed);
    iap_host_queue_version(incoming_ver);
    iap_host_arm_incoming(incoming_ver);
    TEST_ASSERT_EQUAL_INT(FW_OK, iap_update(slot_ok));
    TEST_ASSERT_EQUAL_INT(1, iap_host.erase_calls);
    TEST_ASSERT_EQUAL_INT(1, iap_host.erase_calls_at_ack);
    TEST_ASSERT_EQUAL_INT(1, (int)usart_host.tx_len);
    TEST_ASSERT_EQUAL_UINT8(IAP_ACK, usart_host.tx[0]);
    TEST_ASSERT_EQUAL_INT((int)(FW_SIZE / FLASH_PROGRAM_SIZE),
                          iap_host.program_calls);
    TEST_ASSERT_EQUAL_MEMORY(iap_host.incoming, iap_host.flash, FW_SIZE);
}

void setUp(void)
{
    iap_host_reset();
}

void tearDown(void) {}

void test_listen_matches_magic(void)
{
    iap_host_queue_magic();
    TEST_ASSERT_TRUE(iap_listen(IAP_LISTEN_MS));
}

void test_listen_syncs_after_leading_c(void)
{
    uint8_t bytes[] = { 'C', 'C', '0', '1', '1' };

    usart_host_queue_rx(bytes, sizeof(bytes));
    TEST_ASSERT_TRUE(iap_listen(IAP_LISTEN_MS));
}

void test_listen_times_out(void)
{
    TEST_ASSERT_FALSE(iap_listen(IAP_LISTEN_MS));
}

void test_downgrade_naks_without_erase(void)
{
    fw_image_install_valid(iap_host.flash, 256, "2.0.0");
    iap_host_queue_version("1.0.0");
    TEST_ASSERT_EQUAL_INT(FW_ERR_VERSION, iap_update(true));
    TEST_ASSERT_EQUAL_INT(0, iap_host.erase_calls);
    assert_nak(FW_ERR_VERSION);
}

void test_update_programs_slot_and_reports_verify(void)
{
    fw_handoff_t handoff;

    assert_update_programs("1.0.0", "1.4.2", true);
    iap_report(fw_verify(&handoff));
    TEST_ASSERT_EQUAL_INT(2, (int)usart_host.tx_len);
    TEST_ASSERT_EQUAL_UINT8(IAP_ACK, usart_host.tx[0]);
    TEST_ASSERT_EQUAL_UINT8(IAP_ACK, usart_host.tx[1]);
}

void test_upgrade_major_accepted(void)
{
    assert_update_programs("1.0.0", "2.0.0", true);
}

void test_incoming_leading_digits_accepted(void)
{
    assert_update_programs("1.0.0", "1x", true);
}

void test_corrupt_installed_skips_gate(void)
{
    fw_image_install_valid(iap_host.flash, 256, "2.0.0");
    iap_host.flash[STM32_VECTOR_TABLE_SIZE] ^= 0xFFU;
    iap_host_queue_version("1.0.0");
    iap_host_arm_incoming("1.0.0");
    /* Caller reports the slot failed verify; IAP must not re-check. */
    TEST_ASSERT_EQUAL_INT(FW_OK, iap_update(false));
    TEST_ASSERT_EQUAL_INT(1, iap_host.erase_calls);
}

void test_unparsable_installed_accepted(void)
{
    assert_update_programs("x.0.0", "1.0.0", true);
}

void test_unparsable_incoming_naks(void)
{
    fw_image_install_valid(iap_host.flash, 256, "1.0.0");
    iap_host_queue_version("x.0.0");
    TEST_ASSERT_EQUAL_INT(FW_ERR_VERSION, iap_update(true));
    TEST_ASSERT_EQUAL_INT(0, iap_host.erase_calls);
    assert_nak(FW_ERR_VERSION);
}

void test_timeout_before_version_does_not_erase(void)
{
    TEST_ASSERT_EQUAL_INT(FW_ERR_TIMEOUT, iap_update(false));
    TEST_ASSERT_EQUAL_INT(0, iap_host.erase_calls);
    assert_nak(FW_ERR_TIMEOUT);
}

void test_drain_gives_up_on_continuous_rx(void)
{
    fw_image_install_valid(iap_host.flash, 256, "1.0.0");
    iap_host_queue_version("1.0.0");
    iap_host_arm_incoming("1.0.0");
    iap_host.drain_noise = 1;
    TEST_ASSERT_EQUAL_INT(FW_OK, iap_update(true));
    TEST_ASSERT_EQUAL_INT(1, iap_host.erase_calls);
    TEST_ASSERT_EQUAL_INT(1, iap_host.erase_calls_at_ack);
    TEST_ASSERT_EQUAL_INT(1, (int)usart_host.tx_len);
    TEST_ASSERT_EQUAL_UINT8(IAP_ACK, usart_host.tx[0]);
    TEST_ASSERT_EQUAL_INT((int)(FW_SIZE / FLASH_PROGRAM_SIZE),
                          iap_host.program_calls);
    TEST_ASSERT_EQUAL_MEMORY(iap_host.incoming, iap_host.flash, FW_SIZE);
}

void test_timeout_mid_transfer(void)
{
    uint8_t partial[16];

    fw_image_install_valid(iap_host.flash, 256, "1.0.0");
    iap_host_queue_version("1.0.0");
    memset(partial, 0xA5, sizeof(partial));
    iap_host_arm_bytes(partial, sizeof(partial));
    TEST_ASSERT_EQUAL_INT(FW_ERR_TIMEOUT, iap_update(true));
    TEST_ASSERT_EQUAL_INT(1, iap_host.erase_calls);
    assert_ack_then_nak(FW_ERR_TIMEOUT);
}

void test_unlock_failure_naks_without_ack(void)
{
    fw_image_install_valid(iap_host.flash, 256, "1.0.0");
    iap_host_queue_version("1.0.0");
    iap_host.unlock_ok = false;
    TEST_ASSERT_EQUAL_INT(FW_ERR_FLASH, iap_update(true));
    TEST_ASSERT_EQUAL_INT(0, iap_host.erase_calls);
    TEST_ASSERT_EQUAL_INT(-1, iap_host.erase_calls_at_ack);
    assert_nak(FW_ERR_FLASH);
}

void test_erase_failure_naks_without_ack(void)
{
    fw_image_install_valid(iap_host.flash, 256, "1.0.0");
    iap_host_queue_version("1.0.0");
    iap_host.erase_ok = false;
    TEST_ASSERT_EQUAL_INT(FW_ERR_FLASH, iap_update(true));
    TEST_ASSERT_EQUAL_INT(1, iap_host.erase_calls);
    TEST_ASSERT_EQUAL_INT(-1, iap_host.erase_calls_at_ack);
    assert_nak(FW_ERR_FLASH);
}

void test_flash_error_mid_transfer(void)
{
    fw_image_install_valid(iap_host.flash, 256, "1.0.0");
    iap_host_queue_version("1.0.0");
    iap_host_arm_incoming("1.0.0");
    iap_host.fail_program_after = 1;
    TEST_ASSERT_EQUAL_INT(FW_ERR_FLASH, iap_update(true));
    assert_ack_then_nak(FW_ERR_FLASH);
}

void test_report_failure_naks_with_status(void)
{
    iap_report(FW_ERR_CRC);
    assert_nak(FW_ERR_CRC);
}

void test_erase_fw_skips_bootloader_pages(void)
{
    const uint32_t fw_page0 = BL_SIZE / FLASH_PAGE_SIZE;

    TEST_ASSERT_TRUE(iap_erase_fw());
    TEST_ASSERT_EQUAL_UINT32(fw_page0, iap_host.erase_min_page);
    TEST_ASSERT_EQUAL_UINT32(FLASH_PAGE_COUNT - 1U, iap_host.erase_max_page);
}

void test_program_granule_rejects_below_slot(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_FALSE(iap_program_granule((uintptr_t)FW_BASE - 8U, buf));
    TEST_ASSERT_EQUAL_INT(0, iap_host.program_calls);
}

void test_program_granule_rejects_past_slot(void)
{
    uint8_t buf[FLASH_PROGRAM_SIZE] = { 0 };

    TEST_ASSERT_FALSE(iap_program_granule((uintptr_t)FW_BASE + FW_SIZE, buf));
    TEST_ASSERT_EQUAL_INT(0, iap_host.program_calls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_listen_matches_magic);
    RUN_TEST(test_listen_syncs_after_leading_c);
    RUN_TEST(test_listen_times_out);
    RUN_TEST(test_downgrade_naks_without_erase);
    RUN_TEST(test_update_programs_slot_and_reports_verify);
    RUN_TEST(test_upgrade_major_accepted);
    RUN_TEST(test_incoming_leading_digits_accepted);
    RUN_TEST(test_corrupt_installed_skips_gate);
    RUN_TEST(test_unparsable_installed_accepted);
    RUN_TEST(test_unparsable_incoming_naks);
    RUN_TEST(test_timeout_before_version_does_not_erase);
    RUN_TEST(test_drain_gives_up_on_continuous_rx);
    RUN_TEST(test_timeout_mid_transfer);
    RUN_TEST(test_unlock_failure_naks_without_ack);
    RUN_TEST(test_erase_failure_naks_without_ack);
    RUN_TEST(test_flash_error_mid_transfer);
    RUN_TEST(test_report_failure_naks_with_status);
    RUN_TEST(test_erase_fw_skips_bootloader_pages);
    RUN_TEST(test_program_granule_rejects_below_slot);
    RUN_TEST(test_program_granule_rejects_past_slot);
    return UNITY_END();
}
