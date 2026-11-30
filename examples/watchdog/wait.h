#ifndef WATCHDOG_EXAMPLE_WAIT_H
#define WATCHDOG_EXAMPLE_WAIT_H

#include "device.h"

/*
 * Poll one SysTick period without enabling its interrupt. This demo owns
 * SysTick; cycles must be in 2..STK_RVR_MAX + 1. Restart on each wait so an
 * old COUNTFLAG cannot shorten the next watchdog feed interval.
 */
static inline void wait_cycles(uint32_t cycles)
{
    STK_CSR = 0U;
    STK_RVR = cycles - 1U;
    STK_CVR = 0U;
    STK_CSR = STK_CSR_ENABLE | STK_CSR_CLKSOURCE;
    while ((STK_CSR & STK_CSR_COUNTFLAG) == 0U) {}
    STK_CSR = 0U;
}

#endif /* WATCHDOG_EXAMPLE_WAIT_H */
