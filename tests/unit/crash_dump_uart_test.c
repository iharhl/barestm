/*
 * Host test for crash_dump_uart_report().
 *
 * Links common/crash_dump_uart.c but does not link the USART driver. These
 * symbols replace the real implementations and record output in `output`:
 *   - usart_write_str()
 *   - usart_write_hex32()
 *   - usart_flush_timeout()
 */
#include "unity.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "crash_dump.h"
#include "usart.h"

static char output[4096];
static size_t output_length;
static int fail_after;
static int flush_ok;

static int append_text(const char *text)
{
    size_t i;

    for (i = 0; text[i] != '\0'; i++) {
        if ((fail_after >= 0 && output_length >= (size_t)fail_after) ||
            output_length >= sizeof(output) - 1U) {
            return 0;
        }
        output[output_length++] = text[i];
        output[output_length] = '\0';
    }

    return 1;
}

/* --- Fake USART sinks ------------------------------------------------ */

int usart_write_str(const char *text, uint32_t poll_limit)
{
    (void)poll_limit;
    if (text == 0) {
        return 0;
    }
    return append_text(text);
}

int usart_write_hex32(uint32_t value, uint32_t poll_limit)
{
    char buf[16];

    (void)poll_limit;
    (void)snprintf(buf, sizeof(buf), "0x%08X", (unsigned int)value);
    return append_text(buf);
}

int usart_flush_timeout(uint32_t poll_limit)
{
    (void)poll_limit;
    return flush_ok;
}

/* --------------------------------------------------------------------- */

static void reset_output(void)
{
    output_length = 0U;
    output[0] = '\0';
    fail_after = -1;
    flush_ok = 1;
}

void setUp(void)
{
    reset_output();
}

void tearDown(void)
{
}

void test_complete_dump_is_labeled_hex(void)
{
    crash_dump_t dump;
    uint32_t frame[8];
    unsigned int i;

    for (i = 0U; i < 8U; i++) {
        frame[i] = 0x1000U + i;
    }
    crash_dump_fill(&dump, frame, 0xFFFFFFF9U, CRASH_FAULT_HARDFAULT,
                    0x20000080U);
    dump.timestamp = 0x12345678U;

    TEST_ASSERT_TRUE(
        crash_dump_uart_report((const volatile crash_dump_t *)&dump));
    TEST_ASSERT_NOT_NULL(strstr(output, "CRASH\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "type=0x00000001\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "status=0x00000001\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "pc=0x00001006\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "lr=0x00001005\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "sp=0x20000080\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "eret=0xFFFFFFF9\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "r0=0x00001000\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "r3=0x00001003\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "r12=0x00001004\r\n"));
    TEST_ASSERT_NOT_NULL(strstr(output, "xpsr=0x00001007\r\n"));
    TEST_ASSERT_NULL(strstr(output, "magic="));
    TEST_ASSERT_NULL(strstr(output, "timestamp="));
}

void test_failed_transmission_is_reported(void)
{
    crash_dump_t dump;

    memset(&dump, 0, sizeof(dump));
    dump.magic = CRASH_DUMP_MAGIC;
    fail_after = 4;

    TEST_ASSERT_FALSE(
        crash_dump_uart_report((const volatile crash_dump_t *)&dump));
}

void test_flush_failure_is_reported(void)
{
    crash_dump_t dump;

    memset(&dump, 0, sizeof(dump));
    dump.magic = CRASH_DUMP_MAGIC;
    flush_ok = 0;

    TEST_ASSERT_FALSE(
        crash_dump_uart_report((const volatile crash_dump_t *)&dump));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_complete_dump_is_labeled_hex);
    RUN_TEST(test_failed_transmission_is_reported);
    RUN_TEST(test_flush_failure_is_reported);
    return UNITY_END();
}
