#include "stm32c011xx.h"


void rcc_enable_crc_clock(void)
{
    /* RCC_AHBENR is a register where each bit gates one AHB peripheral.
       Bit 6 (CRCEN) controls the CRC unit. */
    RCC_AHBENR |= RCC_AHBENR_CRCEN;

    /* Dummy read to flush the bus and guarantee clock propagation. */
    (void)RCC_AHBENR;
}
