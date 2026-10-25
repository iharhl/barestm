#include "wwdg.h"
#include "compiler.h"
#include "device.h"
#include "exc_isr.h"
#include "interrupts.h"
#include "rcc.h"

int wwdg_start(wwdg_prescaler_t prescaler,
               uint32_t reload,
               uint32_t window,
               int ewi)
{
    if ((uint32_t)prescaler > (WWDG_CFR_WDGTB_MASK >> WWDG_CFR_WDGTB_POS) ||
        reload < WWDG_COUNTER_MIN || reload > WWDG_COUNTER_MAX ||
        window < WWDG_COUNTER_MIN || window > WWDG_COUNTER_MAX ||
        (ewi != 0 && ewi != 1)) {
        return 0;
    }

    rcc_enable_wwdg_clock();
    /* Verify watchdog enabled by checking the WDGA bit. */
    if ((WWDG_CR & WWDG_CR_WDGA) != 0U) {
        return 0;
    }
    /* Clear any old EWI before enabling the source. */
    wwdg_clear_ewi();
    WWDG_CFR = ((uint32_t)prescaler << WWDG_CFR_WDGTB_POS) | window |
               (ewi ? WWDG_CFR_EWI : 0U);
    if (ewi) {
        /* Enable watchdog interrupt. */
        nvic_enable_irq(WWDG_IRQn);
    }
    WWDG_CR = WWDG_CR_WDGA | reload;
    return 1;
}

int wwdg_feed(uint32_t reload)
{
    if (reload < WWDG_COUNTER_MIN || reload > WWDG_COUNTER_MAX) {
        return 0;
    }
    WWDG_CR = WWDG_CR_WDGA | reload;
    return 1;
}

int wwdg_ewi_pending(void)
{
    return (WWDG_SR & WWDG_SR_EWIF) != 0U;
}

void wwdg_clear_ewi(void)
{
    /* Clear EWIF bit by writing zero. */
    WWDG_SR = 0U;
    /* Read back so the write reaches the WWDG before the handler can
     * return; otherwise the IRQ line may still be high and re-fire. */
    (void)WWDG_SR;
}

void wwdg_debug_freeze(int freeze)
{
    rcc_enable_debug_clock();
    if (freeze) {
        DBG_APB_FZ1 |= DBG_APB_FZ1_WWDG_STOP;
    } else {
        DBG_APB_FZ1 &= ~DBG_APB_FZ1_WWDG_STOP;
    }
}

ATTR_WEAK int wwdg_ewi_cb(void)
{
    return 0; /* Treat the early warning as a crash. */
}

uint32_t wwdg_ewi_service(void)
{
    wwdg_clear_ewi();
    wwdg_feed(WWDG_EWI_FEED);
    return wwdg_ewi_cb() ? 0U : WWDG_CRASH_EWI;
}

/*
 * Strong handler: replaces the weak isr_default alias in the vector table
 * whenever this driver is linked. A crash records the interrupted code's
 * frame and registers, like a HardFault.
 */
EXC_CHECKED_ISR(isr_wwdg, wwdg_ewi_service)
