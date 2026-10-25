#include "unity.h"

#include <stdint.h>
#include <string.h>

/*
 * Host tests for core/bootdata.c.
 *
 * Host setup:
 *   - unit/stubs/{cpu,system}.h shadow the firmware headers
 *   - BOOTDATA_BASE -> simulated SRAM
 *   - RESET_FLAGS_REG -> fake_reset_flags
 *   - system_reset() longjmps out via helpers/halt_trap.h, so
 *     bootdata_iap_enter() stays ATTR_NORETURN as on target
 */

#include "layout.h"

static uint8_t host_sram[SRAM_SIZE] __attribute__((aligned(8)));

#undef BOOTDATA_BASE
#define BOOTDATA_BASE ((uintptr_t)(void *)host_sram)

#include "device.h"

static uint32_t fake_reset_flags;
#undef RESET_FLAGS_REG
#define RESET_FLAGS_REG fake_reset_flags

#include "cpu.h"
#include "helpers/halt_trap.h"
#include "system.h"
#include "bootdata.c"

void setUp(void)
{
    memset(host_sram, 0xA5, sizeof(host_sram));
    fake_reset_flags = 0U;
}

void tearDown(void) {}

void test_iap_enter_sets_magic_and_resets(void)
{
    BOOTDATA->crash.magic = 0U;

    EXPECT_HALT(bootdata_iap_enter());

    TEST_ASSERT_TRUE(reset_called);
    TEST_ASSERT_EQUAL_UINT32(BOOTDATA_IAP_MAGIC, BOOTDATA->iap_request);
    TEST_ASSERT_EQUAL_UINT32(0U, BOOTDATA->crash.magic);

    TEST_ASSERT_TRUE(bootdata_iap_consume());
    TEST_ASSERT_EQUAL_UINT32(0U, BOOTDATA->iap_request);
    TEST_ASSERT_FALSE(bootdata_iap_consume());
}

void test_iap_consume_ignores_garbage(void)
{
    /* setUp fills SRAM with 0xA5: not the magic, so no request. */
    TEST_ASSERT_FALSE(bootdata_iap_consume());
    TEST_ASSERT_EQUAL_HEX32(0xA5A5A5A5U, BOOTDATA->iap_request);
}

void test_init_maps_and_clears_flags(void)
{
    BOOTDATA->crash.magic = CRASH_DUMP_MAGIC;
    BOOTDATA->iap_request = BOOTDATA_IAP_MAGIC;
    /* WWDG reset also drives NRST; LSI ON/RDY bits must be ignored. */
    fake_reset_flags = RCC_CSR2_WWDGRSTF | RCC_CSR2_PINRSTF | 0x3U;

    bootdata_init();

    TEST_ASSERT_EQUAL_HEX32(RESET_CAUSE_WWDG | RESET_CAUSE_PIN,
                            bootdata_reset_cause());
    TEST_ASSERT_BITS_HIGH(RCC_CSR2_RMVF, fake_reset_flags);
    /* Not a power loss: the crash record and IAP request stay valid. */
    TEST_ASSERT_EQUAL_HEX32(CRASH_DUMP_MAGIC, BOOTDATA->crash.magic);
    TEST_ASSERT_EQUAL_HEX32(BOOTDATA_IAP_MAGIC, BOOTDATA->iap_request);
}

void test_init_maps_every_flag(void)
{
    fake_reset_flags = RCC_CSR2_RESET_FLAGS;

    bootdata_init();

    /* C011 has no separate BOR flag. */
    TEST_ASSERT_EQUAL_HEX32(RESET_CAUSE_POR | RESET_CAUSE_PIN | RESET_CAUSE_SW |
                                RESET_CAUSE_IWDG | RESET_CAUSE_WWDG |
                                RESET_CAUSE_LPWR | RESET_CAUSE_OBL,
                            bootdata_reset_cause());
}

void test_init_maps_each_flag_alone(void)
{
    static const struct {
        uint32_t flag;
        uint32_t cause;
    } map[] = {
        { RCC_CSR2_OBLRSTF, RESET_CAUSE_OBL },
        { RCC_CSR2_PINRSTF, RESET_CAUSE_PIN },
        { RCC_CSR2_PWRRSTF, RESET_CAUSE_POR },
        { RCC_CSR2_SFTRSTF, RESET_CAUSE_SW },
        { RCC_CSR2_IWDGRSTF, RESET_CAUSE_IWDG },
        { RCC_CSR2_WWDGRSTF, RESET_CAUSE_WWDG },
        { RCC_CSR2_LPWRRSTF, RESET_CAUSE_LPWR },
    };

    for (size_t i = 0U; i < sizeof(map) / sizeof(map[0]); i++) {
        fake_reset_flags = map[i].flag;
        bootdata_init();
        TEST_ASSERT_EQUAL_HEX32(map[i].cause, bootdata_reset_cause());
    }
}

void test_init_keeps_value_without_flags(void)
{
    /* Firmware after bootloader handoff: flags already cleared. */
    BOOTDATA->reset_cause = RESET_CAUSE_SW | RESET_CAUSE_PIN;
    fake_reset_flags      = 0x3U;

    bootdata_init();

    TEST_ASSERT_EQUAL_HEX32(RESET_CAUSE_SW | RESET_CAUSE_PIN,
                            bootdata_reset_cause());
    TEST_ASSERT_EQUAL_HEX32(0x3U, fake_reset_flags); /* no RMVF write */
}

void test_init_power_on_drops_stale_markers(void)
{
    /* SRAM is random after power-on and may mimic the magic values. */
    BOOTDATA->crash.magic = CRASH_DUMP_MAGIC;
    BOOTDATA->iap_request = BOOTDATA_IAP_MAGIC;
    fake_reset_flags      = RCC_CSR2_PWRRSTF | RCC_CSR2_PINRSTF;

    bootdata_init();

    TEST_ASSERT_EQUAL_HEX32(RESET_CAUSE_POR | RESET_CAUSE_PIN,
                            bootdata_reset_cause());
    TEST_ASSERT_EQUAL_UINT32(0U, BOOTDATA->crash.magic);
    TEST_ASSERT_EQUAL_UINT32(0U, BOOTDATA->iap_request);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_iap_enter_sets_magic_and_resets);
    RUN_TEST(test_iap_consume_ignores_garbage);
    RUN_TEST(test_init_maps_and_clears_flags);
    RUN_TEST(test_init_maps_every_flag);
    RUN_TEST(test_init_maps_each_flag_alone);
    RUN_TEST(test_init_keeps_value_without_flags);
    RUN_TEST(test_init_power_on_drops_stale_markers);
    return UNITY_END();
}
