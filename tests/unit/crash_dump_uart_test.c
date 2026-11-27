/*
 * Host test for crash_dump_uart_report().
 */
#include "unity.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "bootdata.h"
#include "crash_dump.h"
#include "usart_host.h"

void setUp(void)
{
    usart_host_reset();
}

void tearDown(void) {}

void test_complete_dump_is_labeled_hex(void)
{
    crash_dump_t dump;
    const char *out = (const char *)usart_host.tx;

    memset(&dump, 0, sizeof(dump));
    dump.fault_type   = CRASH_FAULT_HARDFAULT;
    dump.timestamp    = 0x0001E240U;
    dump.frame_status = CRASH_DUMP_FRAME_VALID;
    dump.exc_return   = 0xFFFFFFF9U;
    dump.fault_sp     = 0x20000080U;
    for (unsigned i = 0U; i < 8U; i++) {
        dump.frame[i] = 0x1000U + i;
    }
    dump.aux       = 0x20000123U;
    dump.cfsr      = 0x00008000U;
    dump.callee[0] = 0x00000044U;
    dump.msp       = 0x200017F0U;
    dump.icsr      = 0x00000003U;

    TEST_ASSERT_TRUE(
        crash_dump_uart_report((const volatile crash_dump_t *)&dump,
                               RESET_CAUSE_SW | RESET_CAUSE_PIN));
    TEST_ASSERT_NOT_NULL(strstr(out, "CRASH\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "type=0x00000003\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "time=0x0001E240\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "status=0x00000001\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "pc=0x00001006\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "lr=0x00001005\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "sp=0x20000080\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "eret=0xFFFFFFF9\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "r0=0x00001000\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "r3=0x00001003\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "r12=0x00001004\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "xpsr=0x00001007\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "aux=0x20000123\r\n"));
    TEST_ASSERT_NULL(strstr(out, "cfsr="));
    TEST_ASSERT_NOT_NULL(strstr(out, "r4=0x00000044\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "msp=0x200017F0\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "icsr=0x00000003\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(out, "reset=0x0000000C\r\n"));
    TEST_ASSERT_NULL(strstr(out, "magic="));
    TEST_ASSERT_NULL(strstr(out, "reserved="));
}

void test_failed_transmission_is_reported(void)
{
    crash_dump_t dump;

    memset(&dump, 0, sizeof(dump));
    dump.magic            = CRASH_DUMP_MAGIC;
    usart_host.fail_after = 4;

    TEST_ASSERT_FALSE(
        crash_dump_uart_report((const volatile crash_dump_t *)&dump, 0U));
}

void test_flush_failure_is_reported(void)
{
    crash_dump_t dump;

    memset(&dump, 0, sizeof(dump));
    dump.magic          = CRASH_DUMP_MAGIC;
    usart_host.flush_ok = false;

    TEST_ASSERT_FALSE(
        crash_dump_uart_report((const volatile crash_dump_t *)&dump, 0U));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_complete_dump_is_labeled_hex);
    RUN_TEST(test_failed_transmission_is_reported);
    RUN_TEST(test_flush_failure_is_reported);
    return UNITY_END();
}
