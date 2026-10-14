#include "unity.h"

#include <stdint.h>
#include <string.h>

/*
 * Host tests for core/crash_dump.c.
 *
 * Host setup:
 *   - unit/stubs/{cpu,system}.h shadow the firmware headers
 *   - CRASH_DUMP_BASE / CRASH_DUMP_RAM_END -> simulated SRAM
 *   - SCB_ICSR stubbed to 0 after including device.h
 *   - RESET_FLAGS_REG -> fake_reset_flags
 *   - system_halt() / system_reset() longjmp out via helpers/halt_trap.h,
 *     so capture/request_iap stay ATTR_NORETURN as on target
 *
 * ARM fault entry (naked handlers) lives in crash_dump_entry.c and is
 * not part of this host binary.
 */

#include "layout.h"

static uint8_t host_sram[SRAM_SIZE] __attribute__((aligned(8)));

#undef CRASH_DUMP_BASE
#undef CRASH_DUMP_RAM_END
#define CRASH_DUMP_BASE    ((uintptr_t)(void *)host_sram)
#define CRASH_DUMP_RAM_END (CRASH_DUMP_BASE + SRAM_SIZE)

#include "device.h"
#undef SCB_ICSR
#define SCB_ICSR 0U

static uint32_t fake_reset_flags;
#undef RESET_FLAGS_REG
#define RESET_FLAGS_REG fake_reset_flags

#include "cpu.h"
#include "helpers/halt_trap.h"
#include "system.h"
#include "crash_dump.c"

static volatile crash_dump_t *dump_region(void)
{
    return (volatile crash_dump_t *)CRASH_DUMP_BASE;
}

static uint32_t *valid_frame_slot(void)
{
    /* First usable application word after the reserved dump region. */
    return (uint32_t *)(void *)(host_sram + CRASH_DUMP_SIZE);
}

static uint32_t capture_frame_status(uintptr_t frame_address)
{
    EXPECT_HALT(crash_dump_capture((const uint32_t *)frame_address, 0xFFFFFFF9U,
                                   CRASH_FAULT_HARDFAULT, 0U, 0));
    return dump_region()->frame_status;
}

void setUp(void)
{
    memset(host_sram, 0xA5, sizeof(host_sram));
    fake_reset_flags = 0U;
}

void tearDown(void) {}

void test_frame_address_boundaries(void)
{
    const uintptr_t first = CRASH_DUMP_END;
    const uintptr_t last  = CRASH_DUMP_RAM_END - CRASH_DUMP_FRAME_SIZE;

    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_VALID,
                             capture_frame_status(first));
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_VALID,
                             capture_frame_status(last));
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_INVALID,
                             capture_frame_status(first - 8U));
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_INVALID,
                             capture_frame_status(last + 8U));
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_INVALID,
                             capture_frame_status(UINTPTR_MAX));
}

void test_present_requires_magic(void)
{
    volatile crash_dump_t *dump = dump_region();

    dump->magic = 0U;
    TEST_ASSERT_FALSE(crash_dump_present());

    dump->magic = CRASH_DUMP_MAGIC;
    TEST_ASSERT_TRUE(crash_dump_present());
}

void test_clear_only_wipes_magic(void)
{
    volatile crash_dump_t *dump = dump_region();

    dump->magic      = CRASH_DUMP_MAGIC;
    dump->fault_type = CRASH_FAULT_HARDFAULT;
    dump->frame[6]   = 0x08001234U;

    crash_dump_clear();

    TEST_ASSERT_EQUAL_UINT32(0U, dump->magic);
    TEST_ASSERT_FALSE(crash_dump_present());
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_HARDFAULT, dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(0x08001234U, dump->frame[6]);
}

void test_capture_valid_frame(void)
{
    volatile crash_dump_t *dump = dump_region();
    uint32_t *frame             = valid_frame_slot();

    for (unsigned i = 0; i < 8U; i++) {
        frame[i] = 0x1000U + i;
    }

    /* Stale magic must be cleared before republish. */
    dump->magic = CRASH_DUMP_MAGIC;

    EXPECT_HALT(
        crash_dump_capture(frame, 0xFFFFFFF9U, CRASH_FAULT_HARDFAULT, 0U, 0));

    TEST_ASSERT_TRUE(crash_dump_present());
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_MAGIC, dump->magic);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->timestamp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_HARDFAULT, dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFF9U, dump->exc_return);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)frame, dump->fault_sp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_VALID, dump->frame_status);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->iap_request);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->aux);
    for (unsigned i = 0; i < 8U; i++) {
        TEST_ASSERT_EQUAL_UINT32(0x1000U + i, dump->frame[i]);
    }
    TEST_ASSERT_EQUAL_UINT32(0U, dump->cfsr);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->hfsr);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->mmfar);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->bfar);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->msp);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->psp);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->icsr);
    /* Boot information survives a capture. */
    TEST_ASSERT_EQUAL_HEX32(0xA5A5A5A5U, dump->reset_cause);
    for (unsigned i = 0U; i < 8U; i++) {
        TEST_ASSERT_EQUAL_UINT32(0U, dump->callee[i]);
    }
}

void test_capture_invalid_frame_zeros_payload(void)
{
    volatile crash_dump_t *dump = dump_region();
    /* Inside the dump region - must not be dereferenced. */
    const uint32_t *bogus = (const uint32_t *)(uintptr_t)CRASH_DUMP_BASE;

    dump->frame[0] = 0xDEADBEEFU;

    EXPECT_HALT(crash_dump_capture(bogus, 0xFFFFFFFDU, CRASH_FAULT_NMI, 0U, 0));

    TEST_ASSERT_TRUE(crash_dump_present());
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_NMI, dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFDU, dump->exc_return);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)bogus, dump->fault_sp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_INVALID, dump->frame_status);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->frame[0]);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->frame[7]);
}

void test_capture_stores_aux(void)
{
    volatile crash_dump_t *dump = dump_region();
    uint32_t *frame             = valid_frame_slot();

    EXPECT_HALT(crash_dump_capture(frame, 0xFFFFFFF9U, CRASH_FAULT_WDG,
                                   0x20000123U, 0));

    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_WDG, dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(0x20000123U, dump->aux);
}

void test_capture_copies_cpu_snapshot(void)
{
    volatile crash_dump_t *dump = dump_region();
    uint32_t *frame             = valid_frame_slot();
    uint32_t cpu[CRASH_DUMP_CPU_WORDS];

    for (unsigned i = 0U; i < CRASH_DUMP_CPU_WORDS; i++) {
        cpu[i] = 0x200U + i;
    }

    EXPECT_HALT(
        crash_dump_capture(frame, 0xFFFFFFF9U, CRASH_FAULT_HARDFAULT, 0U, cpu));

    for (unsigned i = 0U; i < 8U; i++) {
        TEST_ASSERT_EQUAL_UINT32(0x200U + i, dump->callee[i]);
    }
    TEST_ASSERT_EQUAL_UINT32(0x208U, dump->msp);
    TEST_ASSERT_EQUAL_UINT32(0x209U, dump->psp);
}

void test_capture_staged_finalizes_preloaded_payload(void)
{
    volatile crash_dump_t *dump = dump_region();

    dump->fault_sp     = 0x20000100U;
    dump->frame_status = CRASH_DUMP_FRAME_VALID;
    dump->frame[6]     = 0x08001234U;
    dump->callee[0]    = 0x00000044U;
    dump->msp          = 0x200017F0U;
    dump->psp          = 0x20001000U;

    EXPECT_HALT(
        crash_dump_capture_staged(0xFFFFFFF9U, CRASH_FAULT_HARDFAULT, 0U));

    TEST_ASSERT_TRUE(crash_dump_present());
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_MAGIC, dump->magic);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_HARDFAULT, dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFF9U, dump->exc_return);
    TEST_ASSERT_EQUAL_UINT32(0x20000100U, dump->fault_sp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_VALID, dump->frame_status);
    TEST_ASSERT_EQUAL_UINT32(0x08001234U, dump->frame[6]);
    TEST_ASSERT_EQUAL_UINT32(0x00000044U, dump->callee[0]);
    TEST_ASSERT_EQUAL_UINT32(0x200017F0U, dump->msp);
    TEST_ASSERT_EQUAL_UINT32(0x20001000U, dump->psp);
}

void test_iap_request_sets_magic_without_dump(void)
{
    volatile crash_dump_t *dump = dump_region();

    EXPECT_HALT(crash_dump_request_iap());

    TEST_ASSERT_FALSE(crash_dump_present());
    TEST_ASSERT_TRUE(crash_dump_iap_requested());
    TEST_ASSERT_EQUAL_UINT32(IAP_REQUEST_MAGIC, dump->iap_request);

    crash_dump_clear_iap_request();
    TEST_ASSERT_FALSE(crash_dump_iap_requested());
    TEST_ASSERT_EQUAL_UINT32(0U, dump->iap_request);
}

void test_capture_ends_with_crash_policy(void)
{
    /* Built twice: halts by default, resets with RESET_ON_CRASH. */
    EXPECT_HALT(crash_dump_capture(0, 0U, CRASH_FAULT_WDG, 0U, 0));
    TEST_ASSERT_TRUE(crash_dump_present());
#ifdef RESET_ON_CRASH
    TEST_ASSERT_TRUE(reset_called);
#else
    TEST_ASSERT_FALSE(reset_called);
#endif
}

void test_record_reset_cause_maps_and_clears_flags(void)
{
    volatile crash_dump_t *dump = dump_region();

    dump->magic       = CRASH_DUMP_MAGIC;
    dump->iap_request = IAP_REQUEST_MAGIC;
    /* WWDG reset also drives NRST; LSI ON/RDY bits must be ignored. */
    fake_reset_flags = RCC_CSR2_WWDGRSTF | RCC_CSR2_PINRSTF | 0x3U;

    crash_dump_record_reset_cause();

    TEST_ASSERT_EQUAL_HEX32(RESET_CAUSE_WWDG | RESET_CAUSE_PIN,
                            crash_dump_reset_cause());
    TEST_ASSERT_BITS_HIGH(RCC_CSR2_RMVF, fake_reset_flags);
    /* Not a power loss: the dump and IAP request stay valid. */
    TEST_ASSERT_TRUE(crash_dump_present());
    TEST_ASSERT_TRUE(crash_dump_iap_requested());
}

void test_record_reset_cause_maps_every_flag(void)
{
    fake_reset_flags = RCC_CSR2_RESET_FLAGS;

    crash_dump_record_reset_cause();

    /* C011 has no separate BOR flag. */
    TEST_ASSERT_EQUAL_HEX32(RESET_CAUSE_POR | RESET_CAUSE_PIN | RESET_CAUSE_SW |
                                RESET_CAUSE_IWDG | RESET_CAUSE_WWDG |
                                RESET_CAUSE_LPWR | RESET_CAUSE_OBL,
                            crash_dump_reset_cause());
}

void test_record_reset_cause_keeps_value_without_flags(void)
{
    volatile crash_dump_t *dump = dump_region();

    /* Firmware after bootloader handoff: flags already cleared. */
    dump->reset_cause = RESET_CAUSE_SW | RESET_CAUSE_PIN;
    fake_reset_flags  = 0x3U;

    crash_dump_record_reset_cause();

    TEST_ASSERT_EQUAL_HEX32(RESET_CAUSE_SW | RESET_CAUSE_PIN,
                            crash_dump_reset_cause());
    TEST_ASSERT_EQUAL_HEX32(0x3U, fake_reset_flags); /* no RMVF write */
}

void test_record_reset_cause_power_on_drops_stale_markers(void)
{
    volatile crash_dump_t *dump = dump_region();

    /* SRAM is random after power-on and may mimic the magic values. */
    dump->magic       = CRASH_DUMP_MAGIC;
    dump->iap_request = IAP_REQUEST_MAGIC;
    fake_reset_flags  = RCC_CSR2_PWRRSTF | RCC_CSR2_PINRSTF;

    crash_dump_record_reset_cause();

    TEST_ASSERT_EQUAL_HEX32(RESET_CAUSE_POR | RESET_CAUSE_PIN,
                            crash_dump_reset_cause());
    TEST_ASSERT_FALSE(crash_dump_present());
    TEST_ASSERT_FALSE(crash_dump_iap_requested());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_frame_address_boundaries);
    RUN_TEST(test_present_requires_magic);
    RUN_TEST(test_clear_only_wipes_magic);
    RUN_TEST(test_capture_valid_frame);
    RUN_TEST(test_capture_invalid_frame_zeros_payload);
    RUN_TEST(test_capture_stores_aux);
    RUN_TEST(test_capture_copies_cpu_snapshot);
    RUN_TEST(test_capture_staged_finalizes_preloaded_payload);
    RUN_TEST(test_iap_request_sets_magic_without_dump);
    RUN_TEST(test_capture_ends_with_crash_policy);
    RUN_TEST(test_record_reset_cause_maps_and_clears_flags);
    RUN_TEST(test_record_reset_cause_maps_every_flag);
    RUN_TEST(test_record_reset_cause_keeps_value_without_flags);
    RUN_TEST(test_record_reset_cause_power_on_drops_stale_markers);
    return UNITY_END();
}
