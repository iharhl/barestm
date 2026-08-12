/*
 * Shared STM32C011 startup.
 *
 * Provides the vector table, weak interrupt aliases, C runtime init, and
 * isr_reset. Images link this object via stm32c011::startup (or the
 * firmware layout targets) and only need to define main() plus any IRQ
 * handlers they want to override.
 *
 * isr_reset sequence:
 *   1. Mask configurable interrupts (safe after bootloader handoff).
 *   2. Copy .data and clear .bss.
 *   3. Unmask configurable interrupts.
 *   4. Call main(); halt if it returns.
 *
 * VTOR is owned by the entry path: hardware reset defaults to 0 (bootloader
 * or direct-reset image at 0x08000000); fw_jump() remaps it before handoff.
 */

#include "startup.h"
#include "system.h"

#if CRASH_DUMP_UART_ENABLE || \
    (defined(BOOTLOADER_DEBUG_LOG_ENABLE) && BOOTLOADER_DEBUG_LOG_ENABLE)
#include "usart.h"
#endif

extern int main(void);
extern uint32_t _estack;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sidata;
extern uint32_t _sbss;
extern uint32_t _ebss;

void isr_reset(void);

/* ------------------------------------------------------------------ */
/*  Interrupt handlers                                                */
/* ------------------------------------------------------------------ */

void __attribute__((weak)) isr_default(void)
{
    system_halt();
}

/* Core exceptions (Cortex-M0+). */
void __attribute__((weak, alias("isr_default"))) isr_nmi(void);
void __attribute__((weak, alias("isr_default"))) isr_hardfault(void);
void __attribute__((weak, alias("isr_default"))) isr_svcall(void);
void __attribute__((weak, alias("isr_default"))) isr_pendsv(void);
void __attribute__((weak, alias("isr_default"))) isr_systick(void);

/* Device-specific IRQs (STM32C011F6). */
void __attribute__((weak, alias("isr_default"))) isr_wwdg(void);
void __attribute__((weak, alias("isr_default"))) isr_rtc(void);
void __attribute__((weak, alias("isr_default"))) isr_flash(void);
void __attribute__((weak, alias("isr_default"))) isr_rcc(void);
void __attribute__((weak, alias("isr_default"))) isr_exti0_1(void);
void __attribute__((weak, alias("isr_default"))) isr_exti2_3(void);
void __attribute__((weak, alias("isr_default"))) isr_exti4_15(void);
void __attribute__((weak, alias("isr_default"))) isr_dma1_ch1(void);
void __attribute__((weak, alias("isr_default"))) isr_dma1_ch2_3(void);
void __attribute__((weak, alias("isr_default"))) isr_dmamux(void);
void __attribute__((weak, alias("isr_default"))) isr_adc(void);
void __attribute__((weak, alias("isr_default"))) isr_tim1_brk_up_trg_com(void);
void __attribute__((weak, alias("isr_default"))) isr_tim1_cc(void);
void __attribute__((weak, alias("isr_default"))) isr_tim3(void);
void __attribute__((weak, alias("isr_default"))) isr_tim14(void);
void __attribute__((weak, alias("isr_default"))) isr_tim16(void);
void __attribute__((weak, alias("isr_default"))) isr_tim17(void);
void __attribute__((weak, alias("isr_default"))) isr_usart1(void);
void __attribute__((weak, alias("isr_default"))) isr_usart2(void);
void __attribute__((weak, alias("isr_default"))) isr_i2c1(void);
void __attribute__((weak, alias("isr_default"))) isr_spi1(void);

/* ------------------------------------------------------------------ */
/*  Vector table                                                      */
/* ------------------------------------------------------------------ */

__attribute__((used, section(".isr_vector")))
const ivt_entry_t __isr_vector[STM32C011_VECTOR_COUNT] = {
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
                   STM32C011_VECTOR_COUNT,
               "vector table must contain exactly 48 entries");

/* ------------------------------------------------------------------ */
/*  C runtime                                                         */
/* ------------------------------------------------------------------ */

void runtime_init(void)
{
    const uint32_t *src = &_sidata;
    uint32_t *dst       = &_sdata;

    while (dst != &_edata) {
        *dst++ = *src++;
    }

    dst = &_sbss;
    while (dst != &_ebss) {
        *dst++ = 0U;
    }
}

/* ------------------------------------------------------------------ */
/*  Reset handler                                                     */
/* ------------------------------------------------------------------ */

void isr_reset(void)
{
    irq_disable();

#if CRASH_DUMP_UART_ENABLE || \
    (defined(BOOTLOADER_DEBUG_LOG_ENABLE) && BOOTLOADER_DEBUG_LOG_ENABLE)
    /* Initialise before C runtime work so crash UART / debug log can use USART1
       as soon as the peripheral is ready (including faults during C runtime). */
    (void)usart_init(STARTUP_USART_BRR);
#endif

    runtime_init();
    irq_enable();

    main();
    system_halt();
}
