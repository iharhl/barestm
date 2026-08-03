#include "stm32c011xx.h"


void rcc_enable_crc_clock(void)
{
    /* CRC is an AHB peripheral; CRCEN is AHBENR bit 12. */
    RCC_AHBENR |= RCC_AHBENR_CRCEN;

    /* Dummy read to flush the bus and guarantee clock propagation. */
    (void)RCC_AHBENR;
}
