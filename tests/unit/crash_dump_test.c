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
 *   - HOST_TESTS strips NORETURN so capture/request_iap
 *     can return
 *   - system_halt() records a call and returns
 *
 * ARM fault entry (naked handlers) lives in crash_dump_entry.c and is
 * not part of this host binary.
 */

#include "layout.h"

static uint8_t host_sram[SRAM_SIZE] __attribute__((aligned(8)));
static volatile int halt_count;

#undef CRASH_DUMP_BASE
#undef CRASH_DUMP_RAM_END
#define CRASH_DUMP_BASE    ((uintptr_t)(void *)host_sram)
#define CRASH_DUMP_RAM_END (CRASH_DUMP_BASE + SRAM_SIZE)

void system_halt(void)
{
    halt_count++;
}

void system_reset(void)
{
    halt_count++;
}

#include "device.h"
#undef SCB_ICSR
#define SCB_ICSR 0U

#include "cpu.h"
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
    crash_dump_capture((const uint32_t *)frame_address, 0xFFFFFFF9U,
                       CRASH_FAULT_HARDFAULT, 0U, 0);
    return dump_region()->frame_status;
}

void setUp(void)
{
    memset(host_sram, 0xA5, sizeof(host_sram));
    halt_count = 0;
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

    crash_dump_capture(frame, 0xFFFFFFF9U, CRASH_FAULT_HARDFAULT, 0U, 0);

    TEST_ASSERT_EQUAL_INT(1, halt_count);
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
    TEST_ASSERT_EQUAL_UINT32(0U, dump->reserved);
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

    crash_dump_capture(bogus, 0xFFFFFFFDU, CRASH_FAULT_NMI, 0U, 0);

    TEST_ASSERT_EQUAL_INT(1, halt_count);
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

    crash_dump_capture(frame, 0xFFFFFFF9U, CRASH_FAULT_WDG, 0x20000123U, 0);

    TEST_ASSERT_EQUAL_INT(1, halt_count);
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

    crash_dump_capture(frame, 0xFFFFFFF9U, CRASH_FAULT_HARDFAULT, 0U, cpu);

    TEST_ASSERT_EQUAL_INT(1, halt_count);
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

    crash_dump_capture_staged(0xFFFFFFF9U, CRASH_FAULT_HARDFAULT, 0U);

    TEST_ASSERT_EQUAL_INT(1, halt_count);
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

    crash_dump_request_iap();

    TEST_ASSERT_EQUAL_INT(1, halt_count);
    TEST_ASSERT_FALSE(crash_dump_present());
    TEST_ASSERT_TRUE(crash_dump_iap_requested());
    TEST_ASSERT_EQUAL_UINT32(IAP_REQUEST_MAGIC, dump->iap_request);

    crash_dump_clear_iap_request();
    TEST_ASSERT_FALSE(crash_dump_iap_requested());
    TEST_ASSERT_EQUAL_UINT32(0U, dump->iap_request);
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
    return UNITY_END();
}
