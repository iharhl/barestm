#include "device.h"
#include "rcc.h"

static void rcc_enable(volatile uint32_t *reg, uint32_t mask)
{
    *reg |= mask;
    /* Dummy read to flush the bus and guarantee clock propagation. */
    (void)*reg;
}

static void rcc_disable(volatile uint32_t *reg, uint32_t mask)
{
    *reg &= ~mask;
}

void rcc_enable_crc_clock(void)
{
    /* CRC is an AHB peripheral; CRCEN is AHBENR bit 12. */
    rcc_enable(&RCC_AHBENR, RCC_AHBENR_CRCEN);
}

void rcc_disable_crc_clock(void)
{
    rcc_disable(&RCC_AHBENR, RCC_AHBENR_CRCEN);
}

void rcc_enable_gpioa_clock(void)
{
    rcc_enable(&RCC_IOPENR, RCC_IOPENR_GPIOAEN);
}

void rcc_disable_gpioa_clock(void)
{
    rcc_disable(&RCC_IOPENR, RCC_IOPENR_GPIOAEN);
}

void rcc_enable_usart1_clock(void)
{
    rcc_enable(&RCC_APBENR2, RCC_APBENR2_USART1EN);
}

void rcc_disable_usart1_clock(void)
{
    rcc_disable(&RCC_APBENR2, RCC_APBENR2_USART1EN);
}

void rcc_enable_wwdg_clock(void)
{
    rcc_enable(&RCC_APBENR1, RCC_APBENR1_WWDGEN);
}

void rcc_enable_debug_clock(void)
{
    rcc_enable(&RCC_APBENR1, RCC_APBENR1_DBGEN);
}

uint32_t rcc_reset_flags(void)
{
    return RCC_CSR2 & RCC_CSR2_RESET_FLAGS;
}

void rcc_clear_reset_flags(void)
{
    RCC_CSR2 |= RCC_CSR2_RMVF;
}
