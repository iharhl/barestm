#include "system.h"

/* Inspect in the debugger: startup reached application code. */
volatile uint32_t application_started;

int main(void)
{
    application_started = 1U;
    system_halt();
}
