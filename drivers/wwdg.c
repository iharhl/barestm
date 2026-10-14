#include "wwdg.h"
#include "cpu.h"
#include "crash_dump.h"
#include "device.h"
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
    WWDG_CR  = WWDG_CR_WDGA | reload;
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

ATTR_WEAK void wwdg_ewi_cb(const uint32_t *frame, uint32_t exc_return)
{
    /* We have 1 clock tick until reset. Feed once to ensure crash dump
     * logic has time to execute before WWDG peripheral triggers reset. */
    (void)wwdg_feed(WWDG_COUNTER_MAX);
    crash_dump_capture(frame, exc_return, CRASH_FAULT_WWDG_EWI, 0U, 0);
}

/* Do not built for host tests. */
#ifndef HOST_TESTS
/* clang-format off */

/*
 * Strong handler: replaces the weak isr_default alias in the vector table
 * whenever this driver is linked. User can override wwdg_ewi_cb().
 */
ATTR_NAKED void isr_wwdg(void)
{
    __asm__ __volatile__(
        CPU_ASM_EXC_FRAME              /* r0 = frame, r1 = EXC_RETURN.            */
        "push  {r0, r1, r4, lr}    \n" /* Save cb args and EXC_RETURN; SP 8-aligned. */
        "bl    wwdg_clear_ewi      \n" /* Clear EWIF so the IRQ does not re-fire. */
        "pop   {r0, r1}            \n" /* Restore frame and EXC_RETURN for the cb. */
        "bl    wwdg_ewi_cb         \n" /* frame in r0, EXC_RETURN in r1.          */
        "pop   {r4, pc}            \n" /* Exception return if the cb returns.     */
    );
}
/* clang-format on */
#endif /* HOST_TESTS */
