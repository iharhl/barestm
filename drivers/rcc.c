#include "device.h"
#include "rcc.h"

/*
 * LSERDY poll limit, aimed at about 4 s: twice the ~2 s typical crystal
 * startup. With spins = SYSTEM_CORE_CLOCK_HZ / 2:
 *   wait [s] = spins * cycles_per_poll / SYSTEM_CORE_CLOCK_HZ
 *            = cycles_per_poll / 2
 * so the clock frequency cancels out. On Cortex-M0+ (with no flash wait
 * states):
 * - the -Os loop is 8 cycles, giving 4 s
 * - the -Og loop is 13 cycles, giving 6.5 s
 */
#define RCC_LSE_WAIT_SPINS (SYSTEM_CORE_CLOCK_HZ / 2U)

/* Set mask in a clock-enable register and wait for the clock to propagate. */
static void rcc_enable(volatile uint32_t *reg, uint32_t mask)
{
    *reg |= mask;
    /* Dummy read to flush the bus and guarantee clock propagation. */
    (void)*reg;
}

/* Clear mask in a clock-enable register. */
static void rcc_disable(volatile uint32_t *reg, uint32_t mask)
{
    *reg &= ~mask;
}

void rcc_enable_crc_clock(void)
{
    /* CRC is an AHB peripheral; CRCEN is AHBENR bit 12. */
    rcc_enable(&RCC_AHBENR, RCC_AHBENR_CRCEN);
}

void rcc_disable_crc_clock(void)
{
    rcc_disable(&RCC_AHBENR, RCC_AHBENR_CRCEN);
}

void rcc_enable_gpioa_clock(void)
{
    rcc_enable(&RCC_IOPENR, RCC_IOPENR_GPIOAEN);
}

void rcc_disable_gpioa_clock(void)
{
    rcc_disable(&RCC_IOPENR, RCC_IOPENR_GPIOAEN);
}

void rcc_enable_usart1_clock(void)
{
    rcc_enable(&RCC_APBENR2, RCC_APBENR2_USART1EN);
}

void rcc_disable_usart1_clock(void)
{
    rcc_disable(&RCC_APBENR2, RCC_APBENR2_USART1EN);
}

void rcc_enable_wwdg_clock(void)
{
    rcc_enable(&RCC_APBENR1, RCC_APBENR1_WWDGEN);
}

void rcc_enable_debug_clock(void)
{
    rcc_enable(&RCC_APBENR1, RCC_APBENR1_DBGEN);
}

/*
 * Poll LSERDY until ready.
 * Returns true on a match, false when the spin limit is reached.
 */
static bool rcc_lse_wait(bool ready)
{
    const uint32_t want = ready ? RCC_LSE_RDY : 0U;

    for (uint32_t spins = RCC_LSE_WAIT_SPINS; spins != 0U; spins--) {
        if ((RCC_LSE_REG & RCC_LSE_RDY) == want) {
            return true;
        }
    }
    return false;
}

bool rcc_lse_start(uint32_t drive, bool bypass)
{
    /* Bits outside the mask are reserved or belong to other fields. */
    if ((drive & ~RCC_LSE_DRIVE_MASK) != 0U) {
        return false;
    }

    if ((RCC_LSE_REG & RCC_LSE_ON) == 0U) {
        /*
         * LSEBYP is writable only while LSEON and LSERDY are both 0.
         * LSERDY resets in 6 LSE cycles after a stop.
         */
        if (!rcc_lse_wait(false)) {
            return false;
        }

        uint32_t ctrl = RCC_LSE_REG & ~(RCC_LSE_DRIVE_MASK | RCC_LSE_BYP);
        ctrl |= drive;
        if (bypass) {
            ctrl |= RCC_LSE_BYP;
        }
        RCC_LSE_REG = ctrl;
        RCC_LSE_REG = ctrl | RCC_LSE_ON;
    }

    return rcc_lse_wait(true);
}

bool rcc_lse_ready(void)
{
    return (RCC_LSE_REG & RCC_LSE_RDY) != 0U;
}

void rcc_lse_stop(void)
{
    RCC_LSE_REG &= ~RCC_LSE_ON;
}
