#include "unity.h"

#include <stdint.h>
#include <string.h>

/*
 * Host tests for core/crash_dump.c.
 *
 * Host setup:
 *   - unit/stubs/{cpu,system}.h shadow the firmware headers
 *   - BOOTDATA_BASE / SRAM_END -> simulated SRAM
 *   - SCB_ICSR stubbed to 0 after including device.h
 *   - system_halt() / system_reset() longjmp out via helpers/halt_trap.h,
 *     so capture stays ATTR_NORETURN as on target
 *   - helpers/crash_time_host.c overrides the weak crash_dump_timestamp_cb()
 */

#include "layout.h"

static uint8_t host_sram[SRAM_SIZE] __attribute__((aligned(8)));

#undef BOOTDATA_BASE
#undef SRAM_END
#define BOOTDATA_BASE ((uintptr_t)(void *)host_sram)
#define SRAM_END      (BOOTDATA_BASE + SRAM_SIZE)

#include "device.h"
#undef SCB_ICSR
#define SCB_ICSR 0U

#include "cpu.h"
#include "helpers/crash_time_host.h"
#include "helpers/halt_trap.h"
#include "system.h"
#include "crash_dump.c"

/* The crash record inside host boot data. */
static volatile crash_dump_t *dump_region(void)
{
    return &BOOTDATA->crash;
}

/* An address the capture accepts as a stacked frame. */
static uint32_t *valid_frame_slot(void)
{
    /* First usable application word after the boot-data region. */
    return (uint32_t *)(void *)(host_sram + BOOTDATA_SIZE);
}

/*
 * Capture a HardFault with frame_address and return the recorded frame_status.
 */
static uint32_t capture_frame_status(uintptr_t frame_address)
{
    EXPECT_HALT(crash_dump_finish((const uint32_t *)frame_address, 0xFFFFFFF9U,
                                  CRASH_FAULT_HARDFAULT, 0U));
    return dump_region()->frame_status;
}

void setUp(void)
{
    memset(host_sram, 0xA5, sizeof(host_sram));
}

void tearDown(void) {}

void test_frame_address_boundaries(void)
{
    const uintptr_t first = BOOTDATA_END;
    const uintptr_t last  = SRAM_END - CRASH_DUMP_FRAME_SIZE;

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
        crash_dump_finish(frame, 0xFFFFFFF9U, CRASH_FAULT_HARDFAULT, 0U));

    TEST_ASSERT_TRUE(crash_dump_present());
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_MAGIC, dump->magic);
    TEST_ASSERT_EQUAL_UINT32(CRASH_TIME_HOST_VALUE, dump->timestamp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_HARDFAULT, dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFF9U, dump->exc_return);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)frame, dump->fault_sp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_VALID, dump->frame_status);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->aux);
    for (unsigned i = 0; i < 8U; i++) {
        TEST_ASSERT_EQUAL_UINT32(0x1000U + i, dump->frame[i]);
    }
    TEST_ASSERT_EQUAL_UINT32(0U, dump->cfsr);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->hfsr);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->mmfar);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->bfar);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->icsr);
    /* The rest of the boot data survives a capture. */
    TEST_ASSERT_EQUAL_HEX32(0xA5A5A5A5U, BOOTDATA->iap_request);
    TEST_ASSERT_EQUAL_HEX32(0xA5A5A5A5U, BOOTDATA->reset_cause);
}

void test_capture_invalid_frame_zeros_payload(void)
{
    volatile crash_dump_t *dump = dump_region();
    /* Inside the boot-data region - must not be dereferenced. */
    const uint32_t *bogus = (const uint32_t *)(uintptr_t)BOOTDATA_BASE;

    dump->frame[0] = 0xDEADBEEFU;

    EXPECT_HALT(crash_dump_finish(bogus, 0xFFFFFFFDU, CRASH_FAULT_NMI, 0U));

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

    EXPECT_HALT(crash_dump_finish(frame, 0xFFFFFFF9U, CRASH_FAULT_RTOS_WDG,
                                  0x20000123U));

    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_RTOS_WDG, dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(0x20000123U, dump->aux);
}

void test_finish_keeps_saved_registers(void)
{
    volatile crash_dump_t *dump = dump_region();
    uint32_t *frame             = valid_frame_slot();

    /* crash_dump_save stores these before switching stacks. */
    for (unsigned i = 0U; i < 8U; i++) {
        frame[i]        = 0x3000U + i;
        dump->callee[i] = 0x400U + i;
    }
    dump->msp = 0x200017E0U;
    dump->psp = 0x20000F00U;

    EXPECT_HALT(crash_dump_finish(frame, 0xFFFFFFFDU,
                                  CRASH_FAULT_IRQ_BASE + WWDG_IRQn, 1U));

    TEST_ASSERT_TRUE(crash_dump_present());
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_IRQ_BASE + WWDG_IRQn,
                             dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(1U, dump->aux);
    TEST_ASSERT_EQUAL_UINT32(0xFFFFFFFDU, dump->exc_return);
    TEST_ASSERT_EQUAL_UINT32((uint32_t)(uintptr_t)frame, dump->fault_sp);
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_VALID, dump->frame_status);
    for (unsigned i = 0U; i < 8U; i++) {
        TEST_ASSERT_EQUAL_UINT32(0x3000U + i, dump->frame[i]);
        TEST_ASSERT_EQUAL_UINT32(0x400U + i, dump->callee[i]);
    }
    TEST_ASSERT_EQUAL_UINT32(0x200017E0U, dump->msp);
    TEST_ASSERT_EQUAL_UINT32(0x20000F00U, dump->psp);
}

void test_finish_without_frame(void)
{
    volatile crash_dump_t *dump = dump_region();

    /* system_panic() and isr_default pass no frame. */
    EXPECT_HALT(crash_dump_finish(0, 0U, CRASH_FAULT_PANIC, 0x0800ABCDU));

    TEST_ASSERT_TRUE(crash_dump_present());
    TEST_ASSERT_EQUAL_UINT32(CRASH_FAULT_PANIC, dump->fault_type);
    TEST_ASSERT_EQUAL_UINT32(0x0800ABCDU, dump->aux);
    TEST_ASSERT_EQUAL_UINT32(CRASH_DUMP_FRAME_INVALID, dump->frame_status);
    TEST_ASSERT_EQUAL_UINT32(0U, dump->frame[6]);
}

void test_capture_ends_with_halt(void)
{
    EXPECT_HALT(crash_dump_finish(0, 0U, CRASH_FAULT_RTOS_WDG, 0U));
    TEST_ASSERT_TRUE(crash_dump_present());
    TEST_ASSERT_FALSE(reset_called);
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
    RUN_TEST(test_finish_keeps_saved_registers);
    RUN_TEST(test_finish_without_frame);
    RUN_TEST(test_capture_ends_with_halt);
    return UNITY_END();
}
