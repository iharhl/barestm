#include "unity.h"
#include "device.h"
#include "interrupts.h"

/* Include the production drivers against register fakes. */
static volatile uint32_t fake_kr, fake_pr, fake_rlr, fake_sr, fake_winr;
static volatile uint32_t fake_cr, fake_cfr, fake_wwdg_sr, fake_dbg;
static volatile uint32_t fake_apb1, fake_apb2, fake_ahb, fake_iop;
static uint32_t sr_reads;
static uint32_t initial_busy_reads;
static uint32_t initial_busy_mask;
static int configured_while_initial_update_busy;
static int reload_stuck;
static uint32_t key_accesses;
static uint32_t sr_reads_at_feed;
static uint32_t previous_key[3];
static uint32_t nvic_enabled;
static uint32_t nvic_pending;
static int wwdg_activated;
static int ewi_enabled_while_pending;

/* WWDG_SR access hook: raise EWIF once the WWDG is activated. */
static volatile uint32_t *wwdg_status(void)
{
    if (!wwdg_activated && (fake_cr & WWDG_CR_WDGA) != 0U) {
        wwdg_activated = 1;
        fake_wwdg_sr |= WWDG_SR_EWIF;
        if ((fake_cfr & WWDG_CFR_EWI) != 0U) {
            nvic_pending |= 1U << WWDG_IRQn;
        }
    }
    return &fake_wwdg_sr;
}

/* NVIC stub: clear irqn's pending bit. */
static void fake_nvic_clear_pending_irq(uint32_t irqn)
{
    (void)wwdg_status();
    nvic_pending &= ~(1U << irqn);
}

/* NVIC stub: enable irqn and flag an enable while EWI is still pending. */
static void fake_nvic_enable_irq(uint32_t irqn)
{
    (void)wwdg_status();
    if ((fake_cr & WWDG_CR_WDGA) == 0U || fake_wwdg_sr != 0U ||
        (nvic_pending & (1U << irqn)) != 0U) {
        ewi_enabled_while_pending = 1;
    }
    nvic_enabled |= 1U << irqn;
}

/* Observe consecutive writes without adding test hooks to the driver. */
static volatile uint32_t *iwdg_key(void)
{
    if (key_accesses < 3U) {
        previous_key[key_accesses] = fake_kr;
    }
    if (fake_kr == IWDG_KR_UNLOCK) {
        sr_reads_at_feed = sr_reads;
    }
    key_accesses++;
    return &fake_kr;
}

/* IWDG_SR access hook: report busy for the configured reads. */
static volatile uint32_t *iwdg_status(void)
{
    sr_reads++;
    fake_sr = sr_reads <= initial_busy_reads ? initial_busy_mask : 0U;
    if (fake_sr != 0U && (fake_pr != 0U || fake_rlr != 0U)) {
        configured_while_initial_update_busy = 1;
    }
    if (reload_stuck && fake_rlr == 999U) {
        fake_sr = 2U;
    }
    return &fake_sr;
}

#undef IWDG_KR
#undef IWDG_PR
#undef IWDG_RLR
#undef IWDG_SR
#undef IWDG_WINR
#undef WWDG_CR
#undef WWDG_CFR
#undef WWDG_SR
#undef DBG_APB_FZ1
#undef RCC_APBENR1
#undef RCC_APBENR2
#undef RCC_AHBENR
#undef RCC_IOPENR
#define IWDG_KR                      (*iwdg_key())
#define IWDG_PR                      fake_pr
#define IWDG_RLR                     fake_rlr
#define IWDG_SR                      (*iwdg_status())
#define IWDG_WINR                    fake_winr
#define WWDG_CR                      fake_cr
#define WWDG_CFR                     fake_cfr
#define WWDG_SR                      (*wwdg_status())
#define DBG_APB_FZ1                  fake_dbg
#define RCC_APBENR1                  fake_apb1
#define RCC_APBENR2                  fake_apb2
#define RCC_AHBENR                   fake_ahb
#define RCC_IOPENR                   fake_iop
#define nvic_enable_irq(irqn)        fake_nvic_enable_irq(irqn)
#define nvic_clear_pending_irq(irqn) fake_nvic_clear_pending_irq(irqn)

#include "rcc.c"
#include "iwdg.c"
#include "wwdg.c"

void setUp(void)
{
    fake_kr = fake_pr = fake_rlr = fake_sr = fake_winr = 0U;
    fake_cr = fake_cfr = fake_wwdg_sr = fake_dbg = 0U;
    fake_apb1 = fake_apb2 = fake_ahb = fake_iop = 0U;
    sr_reads = initial_busy_reads        = 0U;
    initial_busy_mask                    = IWDG_SR_PVU | IWDG_SR_RVU;
    configured_while_initial_update_busy = 0;
    reload_stuck                         = 0;
    key_accesses                         = 0U;
    sr_reads_at_feed                     = 0U;
    nvic_enabled                         = 0U;
    nvic_pending                         = 0U;
    wwdg_activated                       = 0;
    ewi_enabled_while_pending            = 0;
    for (uint32_t i = 0U; i < 3U; i++) {
        previous_key[i] = 0U;
    }
}

void tearDown(void) {}

static void test_iwdg_invalid_input_does_not_start(void)
{
    TEST_ASSERT_FALSE(iwdg_start((iwdg_prescaler_t)-1, 999U));
    TEST_ASSERT_FALSE(iwdg_start((iwdg_prescaler_t)7U, 999U));
    TEST_ASSERT_FALSE(iwdg_start(IWDG_DIV_16, 0x1000U));
    TEST_ASSERT_EQUAL_HEX32(0U, fake_kr);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_pr);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_rlr);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_winr);
    TEST_ASSERT_EQUAL_UINT32(0U, sr_reads);
    TEST_ASSERT_EQUAL_UINT32(0U, key_accesses);
}

static void test_iwdg_waits_then_feeds(void)
{
    initial_busy_reads = 3U;
    TEST_ASSERT_TRUE(iwdg_start(IWDG_DIV_16, 999U));
    TEST_ASSERT_EQUAL_UINT32(5U, sr_reads); /* WINR wait + PR/RLR wait */
    TEST_ASSERT_EQUAL_UINT32(sr_reads, sr_reads_at_feed);
    TEST_ASSERT_FALSE(configured_while_initial_update_busy);
    TEST_ASSERT_EQUAL_UINT32(3U, key_accesses);
    TEST_ASSERT_EQUAL_HEX32(0xCCCCU, previous_key[1]);
    TEST_ASSERT_EQUAL_HEX32(0x5555U, previous_key[2]);
    TEST_ASSERT_EQUAL_HEX32(2U, fake_pr);
    TEST_ASSERT_EQUAL_UINT32(999U, fake_rlr);
    TEST_ASSERT_EQUAL_HEX32(0xFFFU, fake_winr);
    TEST_ASSERT_EQUAL_HEX32(0xAAAAU, fake_kr);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_apb1); /* IWDG has no APB gate */
}

static void test_iwdg_range_endpoints(void)
{
    TEST_ASSERT_TRUE(iwdg_start(IWDG_DIV_4, 0U));
    TEST_ASSERT_EQUAL_UINT32(0U, fake_pr);
    TEST_ASSERT_EQUAL_UINT32(0U, fake_rlr);
    setUp();
    TEST_ASSERT_TRUE(iwdg_start(IWDG_DIV_256, 0xFFFU));
    TEST_ASSERT_EQUAL_UINT32(6U, fake_pr);
    TEST_ASSERT_EQUAL_HEX32(0xFFFU, fake_rlr);
}

static void test_iwdg_update_timeout_does_not_feed(void)
{
    initial_busy_reads = UINT32_MAX;
    TEST_ASSERT_FALSE(iwdg_start(IWDG_DIV_16, 999U));
    TEST_ASSERT_EQUAL_UINT32(IWDG_WAIT_SPINS, sr_reads);
    TEST_ASSERT_EQUAL_HEX32(0x5555U, fake_kr);
    TEST_ASSERT_EQUAL_HEX32(0xFFFU, fake_winr);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_rlr);
}

static void test_iwdg_reload_timeout_does_not_feed(void)
{
    reload_stuck = 1;
    TEST_ASSERT_FALSE(iwdg_start(IWDG_DIV_16, 999U));
    TEST_ASSERT_EQUAL_UINT32(IWDG_WAIT_SPINS + 1U, sr_reads);
    TEST_ASSERT_EQUAL_HEX32(0x5555U, fake_kr);
}

static void test_iwdg_waits_for_window_update_before_configuring_and_feeding(
    void)
{
    initial_busy_reads = 3U;
    initial_busy_mask  = IWDG_SR_WVU;
    TEST_ASSERT_TRUE(iwdg_start(IWDG_DIV_16, 999U));
    TEST_ASSERT_FALSE(configured_while_initial_update_busy);
    TEST_ASSERT_EQUAL_UINT32(5U, sr_reads);
    TEST_ASSERT_EQUAL_UINT32(sr_reads, sr_reads_at_feed);
    TEST_ASSERT_EQUAL_HEX32(0xAAAAU, fake_kr);
}

static void test_iwdg_window_timeout_does_not_configure_or_feed(void)
{
    initial_busy_reads = UINT32_MAX;
    initial_busy_mask  = IWDG_SR_WVU;
    TEST_ASSERT_FALSE(iwdg_start(IWDG_DIV_16, 999U));
    TEST_ASSERT_EQUAL_UINT32(IWDG_WAIT_SPINS, sr_reads);
    TEST_ASSERT_FALSE(configured_while_initial_update_busy);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_pr);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_rlr);
    TEST_ASSERT_EQUAL_HEX32(0x5555U, fake_kr);
    TEST_ASSERT_EQUAL_UINT32(2U, key_accesses);
}

static void test_iwdg_feed_preserves_configuration(void)
{
    fake_pr  = 4U;
    fake_rlr = 100U;
    iwdg_feed();
    TEST_ASSERT_EQUAL_HEX32(0xAAAAU, fake_kr);
    TEST_ASSERT_EQUAL_UINT32(4U, fake_pr);
    TEST_ASSERT_EQUAL_UINT32(100U, fake_rlr);
}

static void test_wwdg_invalid_input_writes_nothing(void)
{
    TEST_ASSERT_FALSE(wwdg_start((wwdg_prescaler_t)-1, 127U, 96U, false));
    TEST_ASSERT_FALSE(wwdg_start((wwdg_prescaler_t)8U, 127U, 96U, false));
    TEST_ASSERT_FALSE(wwdg_start(WWDG_DIV_8, 63U, 96U, false));
    TEST_ASSERT_FALSE(wwdg_start(WWDG_DIV_8, 128U, 96U, false));
    TEST_ASSERT_FALSE(wwdg_start(WWDG_DIV_8, 127U, 63U, false));
    TEST_ASSERT_FALSE(wwdg_start(WWDG_DIV_8, 127U, 128U, false));
    TEST_ASSERT_EQUAL_HEX32(0U, fake_apb1);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_cr);
    TEST_ASSERT_EQUAL_HEX32(0U, fake_cfr);
}

static void test_wwdg_c0_prescalers_and_ewi(void)
{
    for (uint32_t p = 0U; p < 8U; p++) {
        setUp();
        fake_apb1    = 1U << 17; /* preserve another peripheral gate */
        fake_wwdg_sr = 1U;
        TEST_ASSERT_TRUE(wwdg_start((wwdg_prescaler_t)p, 127U, 96U, true));
        TEST_ASSERT_EQUAL_HEX32((1U << 17) | 0x800U, fake_apb1);
        TEST_ASSERT_EQUAL_HEX32((p << 11) | 0x200U | 96U, fake_cfr);
        TEST_ASSERT_EQUAL_HEX32(0xFFU, fake_cr);
        TEST_ASSERT_EQUAL_HEX32(0U, fake_wwdg_sr);
        TEST_ASSERT_EQUAL_HEX32(1U << WWDG_IRQn, nvic_enabled);
        TEST_ASSERT_EQUAL_HEX32(0U, nvic_pending);
        TEST_ASSERT_FALSE(ewi_enabled_while_pending);
    }
}

static void test_wwdg_ewi_not_taken_on_activation(void)
{
    TEST_ASSERT_TRUE(wwdg_start(WWDG_DIV_8, 0x7FU, 0x60U, true));
    TEST_ASSERT_TRUE(wwdg_activated);
    TEST_ASSERT_FALSE(wwdg_ewi_pending());
    TEST_ASSERT_EQUAL_HEX32(0U, nvic_pending);
    TEST_ASSERT_EQUAL_HEX32(1U << WWDG_IRQn, nvic_enabled);
    TEST_ASSERT_FALSE(ewi_enabled_while_pending);
}

static void test_wwdg_start_without_ewi_and_range_endpoints(void)
{
    TEST_ASSERT_TRUE(wwdg_start(WWDG_DIV_1, 0x40U, 0x40U, false));
    TEST_ASSERT_EQUAL_HEX32(0x40U, fake_cfr);
    TEST_ASSERT_EQUAL_HEX32(0xC0U, fake_cr);
    TEST_ASSERT_EQUAL_HEX32(0U, nvic_enabled);
    setUp();
    TEST_ASSERT_TRUE(wwdg_start(WWDG_DIV_128, 0x7FU, 0x7FU, false));
    TEST_ASSERT_EQUAL_HEX32(0x387FU, fake_cfr);
}

static void test_wwdg_rejects_reconfiguration_while_running(void)
{
    fake_cr      = 0xF0U;
    fake_cfr     = 0x1234U;
    fake_wwdg_sr = 1U;
    TEST_ASSERT_FALSE(wwdg_start(WWDG_DIV_1, 0x7FU, 0x60U, false));
    TEST_ASSERT_EQUAL_HEX32(0xF0U, fake_cr);
    TEST_ASSERT_EQUAL_HEX32(0x1234U, fake_cfr);
    TEST_ASSERT_EQUAL_HEX32(1U, fake_wwdg_sr);
}

static void test_wwdg_feed_validates_reload_but_does_not_hide_early_calls(void)
{
    fake_cr  = 0xFFU; /* counter still above window: hardware should fault */
    fake_cfr = 0x60U;
    TEST_ASSERT_FALSE(wwdg_feed(0x3FU));
    TEST_ASSERT_FALSE(wwdg_feed(0x80U));
    TEST_ASSERT_EQUAL_HEX32(0xFFU, fake_cr);
    TEST_ASSERT_TRUE(wwdg_feed(0x70U));
    TEST_ASSERT_EQUAL_HEX32(0xF0U, fake_cr);
    TEST_ASSERT_EQUAL_HEX32(0x60U, fake_cfr);
}

static void test_wwdg_acknowledges_without_feeding(void)
{
    fake_cr        = 0xC0U;
    wwdg_activated = 1; /* running since an earlier start */
    TEST_ASSERT_FALSE(wwdg_ewi_pending());
    fake_wwdg_sr = 1U;
    TEST_ASSERT_TRUE(wwdg_ewi_pending());
    wwdg_clear_ewi();
    TEST_ASSERT_FALSE(wwdg_ewi_pending());
    TEST_ASSERT_EQUAL_HEX32(0xC0U, fake_cr);
}

static void test_debug_freeze_preserves_other_peripherals(void)
{
    fake_dbg  = 2U;
    fake_apb1 = 1U << 17;
    iwdg_debug_freeze(true);
    wwdg_debug_freeze(true);
    TEST_ASSERT_EQUAL_HEX32(0x1802U, fake_dbg);
    TEST_ASSERT_EQUAL_HEX32((1U << 17) | (1U << 27), fake_apb1);
    iwdg_debug_freeze(false);
    TEST_ASSERT_EQUAL_HEX32(0x802U, fake_dbg);
    wwdg_debug_freeze(false);
    TEST_ASSERT_EQUAL_HEX32(2U, fake_dbg);
}

static void test_wwdg_default_ewi_cb_requests_capture(void)
{
    TEST_ASSERT_FALSE(wwdg_ewi_cb());
}

static void test_wwdg_ewi_service_clears_feeds_and_requests_capture(void)
{
    fake_cr      = 0xC0U;
    fake_wwdg_sr = 1U;
    /* Default hook returns 0: the shim gets the reason to record. */
    TEST_ASSERT_EQUAL_UINT32(WWDG_CRASH_EWI, wwdg_ewi_service());
    TEST_ASSERT_EQUAL_HEX32(0U, fake_wwdg_sr);
    TEST_ASSERT_EQUAL_HEX32(WWDG_CR_WDGA | WWDG_EWI_FEED, fake_cr);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_iwdg_invalid_input_does_not_start);
    RUN_TEST(test_iwdg_waits_then_feeds);
    RUN_TEST(test_iwdg_range_endpoints);
    RUN_TEST(test_iwdg_update_timeout_does_not_feed);
    RUN_TEST(test_iwdg_reload_timeout_does_not_feed);
    RUN_TEST(test_iwdg_waits_for_window_update_before_configuring_and_feeding);
    RUN_TEST(test_iwdg_window_timeout_does_not_configure_or_feed);
    RUN_TEST(test_iwdg_feed_preserves_configuration);
    RUN_TEST(test_wwdg_invalid_input_writes_nothing);
    RUN_TEST(test_wwdg_c0_prescalers_and_ewi);
    RUN_TEST(test_wwdg_ewi_not_taken_on_activation);
    RUN_TEST(test_wwdg_start_without_ewi_and_range_endpoints);
    RUN_TEST(test_wwdg_rejects_reconfiguration_while_running);
    RUN_TEST(test_wwdg_feed_validates_reload_but_does_not_hide_early_calls);
    RUN_TEST(test_wwdg_acknowledges_without_feeding);
    RUN_TEST(test_debug_freeze_preserves_other_peripherals);
    RUN_TEST(test_wwdg_default_ewi_cb_requests_capture);
    RUN_TEST(test_wwdg_ewi_service_clears_feeds_and_requests_capture);
    return UNITY_END();
}
