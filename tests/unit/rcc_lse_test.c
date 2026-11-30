#include "unity.h"
#include "device.h"

/*
 * Include the production RCC driver against a fake RCC_CSR1. Every access
 * goes through csr1_access(), which models LSERDY and checks the write
 * the driver made since the previous access.
 */
#define LSE_CONFIG    (RCC_CSR1_LSEDRV | RCC_CSR1_LSEBYP)
#define LSE_BUSY      (RCC_CSR1_LSEON | RCC_CSR1_LSERDY)
#define CSR1_RESERVED (1U << 4) /* next to the 1-bit LSEDRV */
#define NEVER         UINT32_MAX

static uint32_t fake_csr1;
static uint32_t csr1_seen;   /* value after the previous access */
static uint32_t ready_after; /* polls with LSEON=1 until LSERDY sets */
static uint32_t off_after;   /* polls with LSEON=0 until LSERDY clears */
static uint32_t on_polls;
static uint32_t off_polls;
static uint32_t accesses;
static int config_written_while_busy;
static int reserved_written;

/*
 * Flag drive/bypass changes made while LSEON or LSERDY was set, or in
 * the same write that sets LSEON, and any write of reserved bit 4.
 */
static void csr1_check_write(void)
{
    if ((fake_csr1 & CSR1_RESERVED) != 0U) {
        reserved_written = 1;
    }
    if (((fake_csr1 ^ csr1_seen) & LSE_CONFIG) != 0U &&
        ((fake_csr1 | csr1_seen) & LSE_BUSY) != 0U) {
        config_written_while_busy = 1;
    }
    csr1_seen = fake_csr1;
}

/*
 * RCC_CSR1 access hook: check the write, then raise or drop LSERDY after the
 * configured polls.
 */
static volatile uint32_t *csr1_access(void)
{
    csr1_check_write();
    accesses++;
    if ((fake_csr1 & RCC_CSR1_LSEON) != 0U) {
        if ((fake_csr1 & RCC_CSR1_LSERDY) == 0U && ++on_polls >= ready_after) {
            fake_csr1 |= RCC_CSR1_LSERDY;
        }
    } else if ((fake_csr1 & RCC_CSR1_LSERDY) != 0U &&
               ++off_polls >= off_after) {
        fake_csr1 &= ~RCC_CSR1_LSERDY;
    }
    csr1_seen = fake_csr1;
    return (volatile uint32_t *)&fake_csr1;
}

#undef RCC_CSR1
#define RCC_CSR1 (*csr1_access())

#include "rcc.c"

void setUp(void)
{
    fake_csr1 = csr1_seen = 0U;
    ready_after           = 1U;
    off_after             = 1U;
    on_polls = off_polls = accesses = 0U;
    config_written_while_busy       = 0;
    reserved_written                = 0;
}

void tearDown(void)
{
    /* Check the last write the driver made. */
    csr1_check_write();
    TEST_ASSERT_FALSE(config_written_while_busy);
    TEST_ASSERT_FALSE(reserved_written);
}

static void test_drive_outside_the_field_touches_nothing(void)
{
    TEST_ASSERT_FALSE(rcc_lse_start(CSR1_RESERVED, false));
    TEST_ASSERT_FALSE(rcc_lse_start(RCC_LSE_DRIVE_HIGH | CSR1_RESERVED, false));
    TEST_ASSERT_FALSE(rcc_lse_start(1U, false)); /* LSEON, not a level */
    TEST_ASSERT_FALSE(rcc_lse_start(UINT32_MAX, false));
    TEST_ASSERT_EQUAL_UINT32(0U, accesses);
}

static void test_default_drive_is_medium_high(void)
{
    TEST_ASSERT_EQUAL_HEX32(RCC_LSE_DRIVE_MEDIUM_HIGH, RCC_LSE_DRIVE_DEFAULT);
    TEST_ASSERT_EQUAL_HEX32(0U, RCC_LSE_DRIVE_MEDIUM_HIGH);
}

static void test_crystal_start_sets_drive_then_waits_for_ready(void)
{
    ready_after = 5U;
    TEST_ASSERT_TRUE(rcc_lse_start(RCC_LSE_DRIVE_MEDIUM_HIGH, false));
    TEST_ASSERT_EQUAL_HEX32(RCC_CSR1_LSEON | RCC_CSR1_LSERDY,
                            fake_csr1 & LSE_BUSY);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_csr1 & RCC_CSR1_LSEDRV);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_csr1 & RCC_CSR1_LSEBYP);
    TEST_ASSERT_EQUAL_UINT32(5U, on_polls);
}

static void test_high_drive_sets_lsedrv_only(void)
{
    TEST_ASSERT_TRUE(rcc_lse_start(RCC_LSE_DRIVE_HIGH, false));
    TEST_ASSERT_EQUAL_HEX32(RCC_CSR1_LSEDRV, fake_csr1 & RCC_CSR1_LSEDRV);
}

static void test_bypass_start_sets_lsebyp(void)
{
    TEST_ASSERT_TRUE(rcc_lse_start(RCC_LSE_DRIVE_DEFAULT, true));
    TEST_ASSERT_EQUAL_HEX32(RCC_CSR1_LSEBYP, fake_csr1 & RCC_CSR1_LSEBYP);
}

static void test_start_keeps_rtc_and_lsco_bits(void)
{
    const uint32_t other =
        (1U << RCC_CSR1_RTCSEL_POS) | RCC_CSR1_RTCEN | RCC_CSR1_LSCOEN;
    fake_csr1 = csr1_seen = other | LSE_CONFIG;
    TEST_ASSERT_TRUE(rcc_lse_start(RCC_LSE_DRIVE_MEDIUM_HIGH, false));
    TEST_ASSERT_EQUAL_HEX32(other, fake_csr1 & other);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_csr1 & LSE_CONFIG);
}

static void test_timeout_returns_false_and_leaves_lse_on(void)
{
    ready_after = NEVER;
    TEST_ASSERT_FALSE(rcc_lse_start(RCC_LSE_DRIVE_MEDIUM_HIGH, false));
    TEST_ASSERT_EQUAL_UINT32(RCC_LSE_WAIT_SPINS, on_polls);
    TEST_ASSERT_EQUAL_HEX32(RCC_CSR1_LSEON, fake_csr1 & LSE_BUSY);
}

static void test_running_lse_keeps_its_config(void)
{
    const uint32_t running = LSE_BUSY | RCC_CSR1_LSEBYP;
    fake_csr1 = csr1_seen = running;
    TEST_ASSERT_TRUE(rcc_lse_start(RCC_LSE_DRIVE_HIGH, false));
    TEST_ASSERT_EQUAL_HEX32(running, fake_csr1);
}

static void test_starting_lse_keeps_its_config_and_waits(void)
{
    const uint32_t starting = RCC_CSR1_LSEON | RCC_CSR1_LSEDRV;
    fake_csr1 = csr1_seen = starting;
    ready_after           = 3U;
    TEST_ASSERT_TRUE(rcc_lse_start(RCC_LSE_DRIVE_MEDIUM_HIGH, true));
    TEST_ASSERT_EQUAL_HEX32(starting | RCC_CSR1_LSERDY, fake_csr1);
    TEST_ASSERT_EQUAL_UINT32(3U, on_polls);
}

static void test_restart_waits_for_lserdy_to_fall(void)
{
    fake_csr1 = csr1_seen = LSE_BUSY;
    off_after             = 3U;
    rcc_lse_stop();
    TEST_ASSERT_TRUE(rcc_lse_start(RCC_LSE_DRIVE_HIGH, true));
    TEST_ASSERT_EQUAL_UINT32(3U, off_polls);
    TEST_ASSERT_EQUAL_HEX32(RCC_CSR1_LSEDRV, fake_csr1 & RCC_CSR1_LSEDRV);
    TEST_ASSERT_EQUAL_HEX32(RCC_CSR1_LSEBYP, fake_csr1 & RCC_CSR1_LSEBYP);
    TEST_ASSERT_EQUAL_HEX32(LSE_BUSY, fake_csr1 & LSE_BUSY);
}

static void test_restart_gives_up_if_lserdy_stays_high(void)
{
    fake_csr1 = csr1_seen = RCC_CSR1_LSERDY;
    off_after             = NEVER;
    TEST_ASSERT_FALSE(rcc_lse_start(RCC_LSE_DRIVE_HIGH, true));
    /* The LSEON check reads CSR1 once before the wait. */
    TEST_ASSERT_EQUAL_UINT32(RCC_LSE_WAIT_SPINS + 1U, off_polls);
    TEST_ASSERT_EQUAL_HEX32(RCC_CSR1_LSERDY, fake_csr1);
}

static void test_stop_clears_only_lseon(void)
{
    const uint32_t other =
        (1U << RCC_CSR1_RTCSEL_POS) | RCC_CSR1_RTCEN | RCC_CSR1_LSEDRV;
    fake_csr1 = csr1_seen = other | LSE_BUSY;
    rcc_lse_stop();
    TEST_ASSERT_EQUAL_HEX32(0U, fake_csr1 & RCC_CSR1_LSEON);
    TEST_ASSERT_EQUAL_HEX32(other, fake_csr1 & other);
}

static void test_ready_reads_lserdy(void)
{
    TEST_ASSERT_FALSE(rcc_lse_ready());
    fake_csr1 = csr1_seen = RCC_CSR1_LSEON | RCC_CSR1_LSERDY;
    TEST_ASSERT_TRUE(rcc_lse_ready());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_drive_outside_the_field_touches_nothing);
    RUN_TEST(test_default_drive_is_medium_high);
    RUN_TEST(test_crystal_start_sets_drive_then_waits_for_ready);
    RUN_TEST(test_high_drive_sets_lsedrv_only);
    RUN_TEST(test_bypass_start_sets_lsebyp);
    RUN_TEST(test_start_keeps_rtc_and_lsco_bits);
    RUN_TEST(test_timeout_returns_false_and_leaves_lse_on);
    RUN_TEST(test_running_lse_keeps_its_config);
    RUN_TEST(test_starting_lse_keeps_its_config_and_waits);
    RUN_TEST(test_restart_waits_for_lserdy_to_fall);
    RUN_TEST(test_restart_gives_up_if_lserdy_stays_high);
    RUN_TEST(test_stop_clears_only_lseon);
    RUN_TEST(test_ready_reads_lserdy);
    return UNITY_END();
}
