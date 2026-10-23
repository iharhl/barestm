/*
 * STM32C011xx vector table and weak handler aliases.
 *
 * Reset lives in core/startup.c; NMI and HardFault are the crash-dump
 * entry handlers in device/arch/<arch>/exc_entry.S. Every other exception
 * and IRQ defaults to isr_default. Override one by defining the matching
 * strong symbol.
 */

#include "compiler.h"
#include "cpu.h"
#include "crash_dump.h"
#include "startup.h"

extern uint32_t _estack;

/*
 * Unhandled exception or IRQ: capture a crash whose fault type is the
 * exception number (16 + IRQ number for device IRQs), then halt.
 */
ATTR_WEAK void isr_default(void)
{
    crash_dump_save(0, 0U, cpu_get_ipsr(), 0U);
}

/* Core exceptions. */
void isr_reset(void);
void isr_nmi(void);
void isr_hardfault(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_svcall(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_pendsv(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_systick(void);

/* Device-specific IRQs (STM32C011F6). */
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_wwdg(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_rtc(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_flash(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_rcc(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_exti0_1(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_exti2_3(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_exti4_15(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_dma1_ch1(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_dma1_ch2_3(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_dmamux(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_adc(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_tim1_brk_up_trg_com(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_tim1_cc(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_tim3(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_tim14(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_tim16(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_tim17(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_usart1(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_usart2(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_i2c1(void);
ATTR_WEAK ATTR_ALIAS(isr_default) void isr_spi1(void);

ATTR_USED ATTR_SECTION(".isr_vector")
const ivt_entry_t __isr_vector[STM32_VECTOR_COUNT] = {
    { .stack_pointer = (uint32_t)(uintptr_t)&_estack },
    { .handler = isr_reset },
    { .handler = isr_nmi },
    { .handler = isr_hardfault },
    { .reserved = 0U },
    { .reserved = 0U },
    { .reserved = 0U },
    { .reserved = 0U },
    { .reserved = 0U },
    { .reserved = 0U },
    { .reserved = 0U },
    { .handler = isr_svcall },
    { .reserved = 0U },
    { .reserved = 0U },
    { .handler = isr_pendsv },
    { .handler = isr_systick },

    /* IRQ0-IRQ31: order fixed by the STM32C011 vector table. */
    { .handler = isr_wwdg },
    { .reserved = 0U }, /* IRQ1: PVM - NA for STM32C011xx */
    { .handler = isr_rtc },
    { .handler = isr_flash },
    { .handler = isr_rcc },
    { .handler = isr_exti0_1 },
    { .handler = isr_exti2_3 },
    { .handler = isr_exti4_15 },
    { .reserved = 0U }, /* IRQ8: USB - NA for STM32C011xx */
    { .handler = isr_dma1_ch1 },
    { .handler = isr_dma1_ch2_3 },
    { .handler = isr_dmamux },
    { .handler = isr_adc },
    { .handler = isr_tim1_brk_up_trg_com },
    { .handler = isr_tim1_cc },
    { .reserved = 0U }, /* IRQ15: TIM2 - NA for STM32C011xx */
    { .handler = isr_tim3 },
    { .reserved = 0U },
    { .reserved = 0U },
    { .handler = isr_tim14 },
    { .reserved = 0U }, /* IRQ20: TIM15 - NA for STM32C011xx */
    { .handler = isr_tim16 },
    { .handler = isr_tim17 },
    { .handler = isr_i2c1 },
    { .reserved = 0U }, /* IRQ24: I2C2 - NA for STM32C011xx */
    { .handler = isr_spi1 },
    { .reserved = 0U }, /* IRQ26: SPI2 - NA for STM32C011xx */
    { .handler = isr_usart1 },
    { .handler = isr_usart2 },
    { .reserved = 0U }, /* IRQ29: USART3/4 - NA for STM32C011xx */
    { .reserved = 0U }, /* IRQ30: FDCAN_IT0 - NA for STM32C011xx */
    { .reserved = 0U }, /* IRQ31: FDCAN_IT1 - NA for STM32C011xx */
};

_Static_assert(sizeof(__isr_vector) / sizeof(__isr_vector[0]) ==
                   STM32_VECTOR_COUNT,
               "vector table must contain exactly 48 entries");
