#include "iwdg.h"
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
    /* (999 + 1) * 16 / 32000 = 0.5 seconds. */
    if (!iwdg_start(IWDG_DIV_16, 999U)) {
        system_halt();
    }

    for (;;) {
        wait_cycles(SYSTEM_CORE_CLOCK_HZ / 10U); /* About 100 ms. */
        if (stall_work != 0U) {
            system_halt();
        }
        completed_work++; /* Replace with application work. */
        iwdg_refresh();
    }
}
