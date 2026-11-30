/* WWDG: finish a periodic job inside the feed window, then feed. */
#include "bootdata.h"
#include "crash_dump.h"
#include "wwdg.h"
#include "system.h"
#include "wait.h"

/*
 * Inspect these in the debugger; set stall_work to 1 to simulate a stuck job.
 * The EWI then captures the stuck PC and halts, and the WWDG resets the MCU:
 * after reboot crashed is 1, the dump's fault_type is the WWDG exception
 * (CRASH_FAULT_IRQ_BASE + WWDG_IRQn) with aux WWDG_CRASH_EWI,
 * and reset_cause has RESET_CAUSE_WWDG set.
 */
static volatile uint32_t reset_cause;
static volatile uint32_t crashed;
static volatile uint32_t completed_work;
static volatile uint32_t stall_work;

int main(void)
{
    reset_cause = bootdata_reset_cause();
    crashed     = (uint32_t)crash_dump_present();
    crash_dump_clear();
    /*
     * At 12 MHz PCLK, divider 8 gives 2.73 ms per counter tick.
     * Reload 0x7F and window 0x60 allow feeding after about 85 ms;
     * without a feed, EWI fires after about 172 ms.
     */
    if (!wwdg_start(WWDG_DIV_8, 0x7FU, 0x60U, true)) {
        system_halt();
    }

    for (;;) {
        /*
         * PCLK equals the core clock at reset. Wait 44 watchdog ticks
         * (about 120 ms), leaving counter near 0x53 inside the window.
         */
        wait_cycles(4096U * 8U * 44U);
        while (stall_work != 0U) {
            /* Spin with IRQs enabled so EWI can capture this PC. */
        }
        completed_work++; /* Replace with application work. */
        (void)wwdg_feed(0x7FU);
    }
}
