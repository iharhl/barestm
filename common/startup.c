/*
 * Shared STM32C011 startup.
 *
 * Provides the vector table, weak interrupt aliases, C runtime init, and
 * Reset_Handler. Images link this object via stm32c011::startup (or the
 * firmware layout targets) and only need to define main() plus any IRQ
 * handlers they want to override.
 *
 * Reset_Handler sequence:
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

#if STM32C011_CRASH_DUMP_UART_ENABLE || \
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

void Reset_Handler(void);

/* ------------------------------------------------------------------ */
/*  Interrupt handlers                                                */
/* ------------------------------------------------------------------ */

void __attribute__((weak)) Default_Handler(void)
{
    system_halt();
}

/* Core exceptions (Cortex-M0+). */
void __attribute__((weak, alias("Default_Handler"))) NMI_Handler(void);
void __attribute__((weak, alias("Default_Handler"))) HardFault_Handler(void);
void __attribute__((weak, alias("Default_Handler"))) SVCall_Handler(void);
void __attribute__((weak, alias("Default_Handler"))) PendSV_Handler(void);
void __attribute__((weak, alias("Default_Handler"))) SysTick_Handler(void);

/* Device-specific IRQs (STM32C011F6). */
void __attribute__((weak, alias("Default_Handler"))) WWDG_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) RTC_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) FLASH_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) RCC_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) EXTI0_1_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) EXTI2_3_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) EXTI4_15_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) DMA1_Channel1_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) DMA1_Channel2_3_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) DMAMUX_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) ADC_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) TIM1_BRK_UP_TRG_COM_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) TIM1_CC_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) TIM3_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) TIM14_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) TIM16_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) TIM17_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) USART1_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) USART2_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) I2C1_IRQHandler(void);
void __attribute__((weak, alias("Default_Handler"))) SPI1_IRQHandler(void);

/* ------------------------------------------------------------------ */
/*  Vector table                                                      */
/* ------------------------------------------------------------------ */

__attribute__((used, section(".vectors")))
const startup_vector_entry_t __isr_vector[STM32C011_VECTOR_COUNT] = {
    { .stack_pointer = (uint32_t)(uintptr_t)&_estack },
    { .handler = Reset_Handler },
    { .handler = NMI_Handler },
    { .handler = HardFault_Handler },
    { .stack_pointer = 0U }, { .stack_pointer = 0U },
    { .stack_pointer = 0U }, { .stack_pointer = 0U },
    { .stack_pointer = 0U }, { .stack_pointer = 0U },
    { .stack_pointer = 0U }, /* Reserved */
    { .handler = SVCall_Handler },
    { .stack_pointer = 0U }, { .stack_pointer = 0U }, /* Reserved */
    { .handler = PendSV_Handler },
    { .handler = SysTick_Handler },

    /* IRQ0-IRQ31: order fixed by the STM32C011 vector table. */
    { .handler = WWDG_IRQHandler },
    { .stack_pointer = 0U }, /* IRQ1: PVM - NA for STM32C011xx */
    { .handler = RTC_IRQHandler },
    { .handler = FLASH_IRQHandler },
    { .handler = RCC_IRQHandler },
    { .handler = EXTI0_1_IRQHandler },
    { .handler = EXTI2_3_IRQHandler },
    { .handler = EXTI4_15_IRQHandler },
    { .stack_pointer = 0U }, /* IRQ8: USB - NA for STM32C011xx */
    { .handler = DMA1_Channel1_IRQHandler },
    { .handler = DMA1_Channel2_3_IRQHandler },
    { .handler = DMAMUX_IRQHandler },
    { .handler = ADC_IRQHandler },
    { .handler = TIM1_BRK_UP_TRG_COM_IRQHandler },
    { .handler = TIM1_CC_IRQHandler },
    { .stack_pointer = 0U }, /* IRQ15: TIM2 - NA for STM32C011xx */
    { .handler = TIM3_IRQHandler },
    { .stack_pointer = 0U }, { .stack_pointer = 0U }, /* Reserved */
    { .handler = TIM14_IRQHandler },
    { .stack_pointer = 0U }, /* IRQ20: TIM15 - NA for STM32C011xx */
    { .handler = TIM16_IRQHandler },
    { .handler = TIM17_IRQHandler },
    { .handler = I2C1_IRQHandler },
    { .stack_pointer = 0U }, /* IRQ24: I2C2 - NA for STM32C011xx */
    { .handler = SPI1_IRQHandler },
    { .stack_pointer = 0U }, /* IRQ26: SPI2 - NA for STM32C011xx */
    { .handler = USART1_IRQHandler },
    { .handler = USART2_IRQHandler },
    { .stack_pointer = 0U }, /* IRQ29: USART3/4 - NA for STM32C011xx */
    { .stack_pointer = 0U }, /* IRQ30: FDCAN_IT0 - NA for STM32C011xx */
    { .stack_pointer = 0U }, /* IRQ31: FDCAN_IT1 - NA for STM32C011xx */
};

_Static_assert(
    sizeof(__isr_vector) / sizeof(__isr_vector[0]) ==
        STM32C011_VECTOR_COUNT,
    "vector table must contain exactly 48 entries");

/* ------------------------------------------------------------------ */
/*  C runtime                                                         */
/* ------------------------------------------------------------------ */

void runtime_init(void)
{
    const uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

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

void Reset_Handler(void)
{
    interrupts_disable();

#if STM32C011_CRASH_DUMP_UART_ENABLE || \
    (defined(BOOTLOADER_DEBUG_LOG_ENABLE) && BOOTLOADER_DEBUG_LOG_ENABLE)
    /* Initialise before C runtime work so crash UART / debug log can use USART1
       as soon as the peripheral is ready (including faults during C runtime). */
    (void)usart_init(STM32C011_USART_BRR);
#endif

    runtime_init();
    interrupts_enable();

    main();
    system_halt();
}
