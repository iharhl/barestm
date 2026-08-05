/*
 * Minimal startup for STM32C011F6 (Cortex-M0+).
 *
 * The hardware loads the initial SP from address 0x08000000 and the
 * reset vector (PC) from 0x08000004. Both live in the .vectors section
 * placed by the linker script at flash origin.
 *
 * TIMELINE (power-on / reset):
 *   1. CPU reads _estack from 0x08000000 -> initial MSP
 *   2. CPU reads Reset_Handler addr from 0x08000004 -> initial PC
 *   3. Reset_Handler does C runtime init:
 *      a. Copy .data from flash (LMA, _sidata) -> RAM (VMA, _sdata.._edata)
 *      b. Zero-fill .bss  (RAM, _sbss.._ebss)
 *      c. Call main()
 *   4. main() runs the bootloader logic (CRC verify + jump).
 *   5. If main() returns, loop forever.
 *
 * INTERRUPT MODEL:
 *   All interrupt handlers are declared as weak aliases to the
 *   Default_Handler (an infinite loop). The firmware can override
 *   any handler by defining it with the same symbol name.
 */

#include "startup.h"
#include "system.h"

extern int main(void);

void Reset_Handler(void);

/* ------------------------------------------------------------------ */
/*  Interrupt handlers                                                */
/* ------------------------------------------------------------------ */
/*
 * Default_Handler is the catch-all: a weak infinite loop.
 * Every exception/interrupt below is a weak alias to it.
 */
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
/*
 * The Cortex-M0+ expects the table at the start of the bootloader flash
 * region (0x08000000). The linker script places the .vectors section there.
 *
 * Entry 0: initial stack pointer (address of _estack)
 * Entry 1: reset vector (Reset_Handler)
 * Entries 2-15: system exceptions
 * Entries 16-47: device IRQs 0-31
 */
extern uint32_t _estack;

__attribute__((used, section(".vectors")))
const startup_vector_entry_t __isr_vector[] = {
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

    /* IRQ0-IRQ31: the order is fixed by the STM32C011 vector table. */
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
    "bootloader vector table must contain exactly 48 entries");

/* ------------------------------------------------------------------ */
/*  Reset handler                                                     */
/* ------------------------------------------------------------------ */
/*
 * Called by the hardware after the initial SP and PC are loaded from
 * the vector table. The stack pointer is already valid at this point,
 * so we can use local variables and call functions.
 */
void Reset_Handler(void)
{
    runtime_init();

    /* Jump to the user's initialisation code. */
    main();

    /* If main() returns, loop forever. */
    system_halt();
}
