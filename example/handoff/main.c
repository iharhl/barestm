#include "system.h"

#if EXAMPLE_IAP_ENABLE
#include "crash_dump.h"

/* Set to 1 in the debugger while running to enter the UART update loop. */
volatile uint32_t request_update;
#endif

volatile uint32_t application_started;

int main(void)
{
    application_started = 1U;

#if EXAMPLE_IAP_ENABLE
    while (request_update == 0U) {
        __asm__ volatile("nop");
    }
    crash_dump_request_iap();
#else
    system_halt();
#endif
}
