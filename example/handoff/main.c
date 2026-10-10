#include "cpu.h"
#include "crash_dump.h"

/* Set to 1 in the debugger while running to enter the UART update loop. */
volatile uint32_t request_update;

volatile uint32_t application_started;

int main(void)
{
    application_started = 1U;

    while (request_update == 0U) {
        cpu_nop();
    }
    crash_dump_request_iap();
}
