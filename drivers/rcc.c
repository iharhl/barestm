#include "stm32c011xx.h"
#include "rcc.h"


static void rcc_enable(volatile uint32_t *reg, uint32_t mask)
{
    *reg |= mask;
    /* Dummy read to flush the bus and guarantee clock propagation. */
    (void)*reg;
}

void rcc_enable_crc_clock(void)
{
    /* CRC is an AHB peripheral; CRCEN is AHBENR bit 12. */
    rcc_enable(&RCC_AHBENR, RCC_AHBENR_CRCEN);
}

void rcc_enable_gpioa_clock(void)
{
    rcc_enable(&RCC_IOPENR, RCC_IOPENR_GPIOAEN);
}

void rcc_enable_usart1_clock(void)
{
    rcc_enable(&RCC_APBENR2, RCC_APBENR2_USART1EN);
}
