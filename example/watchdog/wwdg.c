/* WWDG: finish a periodic job inside the refresh window, then refresh. */
#include "wwdg.h"
#include "rcc.h"
#include "system.h"
#include "wait.h"

/* Inspect these in the debugger; set stall_work to 1 to simulate a stuck job. */
static volatile uint32_t reset_flags;
static volatile uint32_t completed_work;
static volatile uint32_t stall_work;

int main(void)
{
    reset_flags = rcc_reset_flags();
    rcc_clear_reset_flags();
    /* At 12 MHz PCLK, divider 8 gives 2.73 ms per counter tick.
     * Reload 0x7F and window 0x60 allow refresh after about 85 ms;
     * without a refresh, the watchdog resets after about 175 ms. */
    if (!wwdg_start(WWDG_DIV_8, 0x7FU, 0x60U, 0)) {
        system_halt();
    }

    for (;;) {
        /* PCLK equals the core clock at reset. Wait 44 watchdog ticks
         * (about 120 ms), leaving counter near 0x53 inside the window. */
        wait_cycles(4096U * 8U * 44U);
        if (stall_work != 0U) {
            system_halt();
        }
        completed_work++; /* Replace with application work. */
        (void)wwdg_refresh(0x7FU);
    }
}
