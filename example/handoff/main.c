#include "cpu.h"
#include "bootdata.h"
#include "usart.h"

/* Set to 1 in the debugger while running to enter the UART update loop. */
volatile uint32_t request_update;

volatile uint32_t application_started;

int main(void)
{
    /* Crash reports go out on this console at fault time. */
    (void)usart_console_init(CONSOLE_USART_BRR);

    application_started = 1U;

    while (request_update == 0U) {
        cpu_nop();
    }
    bootdata_iap_enter();
}
