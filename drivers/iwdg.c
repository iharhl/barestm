#include "iwdg.h"
#include "device.h"
#include "rcc.h"

#define IWDG_WAIT_SPINS 1000000U

/*
 * Wait for configuration writes to reach the LSI clock domain.
 * Returns true when complete, false when the spin limit is reached.
 */
static bool iwdg_wait_update(void)
{
    uint32_t spins = IWDG_WAIT_SPINS;

    while ((IWDG_SR & IWDG_SR_UPDATE_MASK) != 0U) {
        if (--spins == 0U) {
            return false;
        }
    }
    return true;
}

bool iwdg_start(iwdg_prescaler_t prescaler, uint32_t reload)
{
    if ((uint32_t)prescaler > IWDG_DIV_256 || reload > IWDG_RELOAD_MAX) {
        return false;
    }

    /* Starting forces LSI on; no APB clock gate or RTOS tick is needed. */
    IWDG_KR = IWDG_KR_START;
    IWDG_KR = IWDG_KR_UNLOCK;

#ifdef IWDG_WINR
    /*
     * The maximum window value allows feeding at any counter value.
     * Writing WINR also reloads the counter.
     */
    IWDG_WINR = IWDG_RELOAD_MAX;
#endif
    /* Finish pending updates before changing the prescaler and reload. */
    if (!iwdg_wait_update()) {
        return false;
    }

    IWDG_PR  = (uint32_t)prescaler;
    IWDG_RLR = reload;
    /* Apply both settings before feeding with the new reload value. */
    if (!iwdg_wait_update()) {
        return false;
    }
    iwdg_feed();
    return true;
}

void iwdg_feed(void)
{
    IWDG_KR = IWDG_KR_REFRESH;
}

void iwdg_debug_freeze(bool freeze)
{
    rcc_enable_debug_clock();
    if (freeze) {
        DBG_APB_FZ1 |= DBG_APB_FZ1_IWDG_STOP;
    } else {
        DBG_APB_FZ1 &= ~DBG_APB_FZ1_IWDG_STOP;
    }
}
