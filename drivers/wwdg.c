#include "wwdg.h"
#include "device.h"
#include "rcc.h"

int wwdg_start(wwdg_prescaler_t prescaler,
               uint32_t reload,
               uint32_t window,
               int early_warning)
{
    if ((uint32_t)prescaler > (WWDG_CFR_WDGTB_MASK >> WWDG_CFR_WDGTB_POS) ||
        reload < WWDG_COUNTER_MIN || reload > WWDG_COUNTER_MAX ||
        window < WWDG_COUNTER_MIN || window > WWDG_COUNTER_MAX ||
        (early_warning != 0 && early_warning != 1)) {
        return 0;
    }

    rcc_enable_wwdg_clock();
    /* Verify watchdog enabled by checking the WDGA bit. */
    if ((WWDG_CR & WWDG_CR_WDGA) != 0U) {
        return 0;
    }
    /* Clear any old early warning before enabling the source. */
    wwdg_clear_early_warning();
    WWDG_CFR = ((uint32_t)prescaler << WWDG_CFR_WDGTB_POS) | window |
               (early_warning ? WWDG_CFR_EWI : 0U);
    WWDG_CR  = WWDG_CR_WDGA | reload;
    return 1;
}

int wwdg_refresh(uint32_t reload)
{
    if (reload < WWDG_COUNTER_MIN || reload > WWDG_COUNTER_MAX) {
        return 0;
    }
    WWDG_CR = WWDG_CR_WDGA | reload;
    return 1;
}

int wwdg_early_warning_pending(void)
{
    return (WWDG_SR & WWDG_SR_EWIF) != 0U;
}

void wwdg_clear_early_warning(void)
{
    /* Clear EWIF bit by writing zero. */
    WWDG_SR = 0U;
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
