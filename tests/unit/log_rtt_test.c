/* Host test for the RTT log backend functions. */
#include "unity.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "log.h"
#include "SEGGER_RTT.h"

static char rtt_read_buf[RTT_BUFFER_SIZE + 1U];
static char payload[RTT_BUFFER_SIZE];

/* Read everything in RTT up-buffer 0 into rtt_read_buf as a string. */
static void rtt_read_all(void)
{
    memset(rtt_read_buf, 0, sizeof(rtt_read_buf));
    (void)SEGGER_RTT_ReadUpBuffer(0U, rtt_read_buf, sizeof(rtt_read_buf) - 1U);
}

void setUp(void)
{
    /* Simulate runtime BSS initialization; the first write must initialize RTT. */
    memset(&_SEGGER_RTT, 0, sizeof(_SEGGER_RTT));
    memset(payload, 'x', sizeof(payload));
}

void tearDown(void) {}

void test_write_str_round_trips(void)
{
    LOG_TEXT("hello\n");
    rtt_read_all();

    TEST_ASSERT_EQUAL_STRING("hello\n", rtt_read_buf);
}

void test_write_strn_truncates(void)
{
    LOG_TEXT_N("abcdef", 3U);
    rtt_read_all();

    TEST_ASSERT_EQUAL_STRING("abc", rtt_read_buf);
}

void test_write_strn_stops_at_nul(void)
{
    LOG_TEXT_N("abc\0xyz", 6U);
    rtt_read_all();

    TEST_ASSERT_EQUAL_STRING("abc", rtt_read_buf);
}

void test_write_hex32_format(void)
{
    LOG_HEX32(0xDEADBEEFU);
    rtt_read_all();

    TEST_ASSERT_EQUAL_STRING("0xDEADBEEF", rtt_read_buf);
}

void test_flush_is_a_no_op(void)
{
    LOG_TEXT("x");
    LOG_FLUSH();
    rtt_read_all();
    TEST_ASSERT_EQUAL_STRING("x", rtt_read_buf);
}

void test_full_buffer_skips_write_and_recovers_after_drain(void)
{
    const size_t capacity = sizeof(payload) - 1U;
    LOG_TEXT_N(payload, capacity);
    LOG_TEXT("!");
    rtt_read_all();
    TEST_ASSERT_EQUAL_UINT(capacity, strlen(rtt_read_buf));
    TEST_ASSERT_EQUAL_MEMORY(payload, rtt_read_buf, capacity);

    LOG_TEXT("!");
    rtt_read_all();
    TEST_ASSERT_EQUAL_STRING("!", rtt_read_buf);
}

void test_oversized_write_is_dropped_whole(void)
{
    LOG_TEXT_N(payload, sizeof(payload));
    rtt_read_all();
    TEST_ASSERT_EQUAL_STRING("", rtt_read_buf);
    LOG_TEXT("!");
    rtt_read_all();
    TEST_ASSERT_EQUAL_STRING("!", rtt_read_buf);
}

void test_write_wraps_after_drain(void)
{
    const size_t capacity = sizeof(payload) - 1U;
    LOG_TEXT_N(payload, capacity);
    rtt_read_all();
    for (size_t i = 0; i < capacity; i++) {
        payload[i] = (char)('a' + i % 26U);
    }
    LOG_TEXT_N(payload, capacity);
    rtt_read_all();
    TEST_ASSERT_EQUAL_UINT(capacity, strlen(rtt_read_buf));
    TEST_ASSERT_EQUAL_MEMORY(payload, rtt_read_buf, capacity);
}

void test_multicall_record_can_drop_value_but_accept_newline(void)
{
    const size_t prefix_len = sizeof(payload) - 2U;
    LOG_TEXT_N(payload, prefix_len);
    LOG_HEX32(0xDEADBEEFU); /* Only one byte remains: this write is skipped. */
    LOG_TEXT("\n");
    rtt_read_all();
    TEST_ASSERT_EQUAL_UINT(prefix_len + 1U, strlen(rtt_read_buf));
    if (prefix_len != 0U) {
        TEST_ASSERT_EQUAL_MEMORY(payload, rtt_read_buf, prefix_len);
    }
    TEST_ASSERT_EQUAL_CHAR('\n', rtt_read_buf[prefix_len]);
}

void test_second_up_buffer_is_the_applications(void)
{
    static char trace_buf[16];
    char trace_read[sizeof(trace_buf)] = { 0 };

    TEST_ASSERT_EQUAL_INT(
        0, SEGGER_RTT_ConfigUpBuffer(1U, "trace", trace_buf, sizeof(trace_buf),
                                     SEGGER_RTT_MODE_NO_BLOCK_SKIP));
    TEST_ASSERT_EQUAL_UINT(2U, SEGGER_RTT_Write(1U, "ab", 2U));
    LOG_TEXT("log");

    rtt_read_all();
    TEST_ASSERT_EQUAL_STRING("log", rtt_read_buf);
    (void)SEGGER_RTT_ReadUpBuffer(1U, trace_read, sizeof(trace_read) - 1U);
    TEST_ASSERT_EQUAL_STRING("ab", trace_read);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_write_str_round_trips);
    RUN_TEST(test_write_strn_truncates);
    RUN_TEST(test_write_strn_stops_at_nul);
    RUN_TEST(test_write_hex32_format);
    RUN_TEST(test_flush_is_a_no_op);
    RUN_TEST(test_full_buffer_skips_write_and_recovers_after_drain);
    RUN_TEST(test_oversized_write_is_dropped_whole);
    RUN_TEST(test_write_wraps_after_drain);
    RUN_TEST(test_multicall_record_can_drop_value_but_accept_newline);
    RUN_TEST(test_second_up_buffer_is_the_applications);
    return UNITY_END();
}
