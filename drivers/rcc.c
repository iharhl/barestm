#include "stm32c011xx.h"


void rcc_enable_crc_clock(void)
{
    /* CRC is an AHB peripheral; CRCEN is AHBENR bit 12. */
    RCC_AHBENR |= RCC_AHBENR_CRCEN;

    /* Dummy read to flush the bus and guarantee clock propagation. */
    (void)RCC_AHBENR;
}

void rcc_enable_gpioa_clock(void)
{
    RCC_IOPENR |= RCC_IOPENR_GPIOAEN;

    /* Dummy read to flush the bus and guarantee clock propagation. */
    (void)RCC_IOPENR;
}

void rcc_enable_usart1_clock(void)
{
    RCC_APBENR2 |= RCC_APBENR2_USART1EN;

    /* Dummy read to flush the bus and guarantee clock propagation. */
    (void)RCC_APBENR2;
}
