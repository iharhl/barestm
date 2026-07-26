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
 *   3. Reset_Handler runs (C runtime init):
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

#include "system.h"

/* Symbols defined by the linker script for .data / .bss boundaries. */
extern unsigned long _sdata, _edata, _sidata;
extern unsigned long _sbss, _ebss;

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
 * The Cortex-M0+ expects the table at the start of flash. The linker
 * script places the .vectors section at 0x08000000.
 *
 * Entry 0: initial stack pointer (address of _estack)
 * Entry 1: reset vector (Reset_Handler)
 * Entries 2-15: system exceptions
 * Entries 16+: device IRQs
 */
extern void _estack(void);

__attribute__((section(".vectors")))
void (* const __isr_vector[])(void) = {
    &_estack,
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    0, 0, 0, 0, 0, 0, 0,    /* Reserved */
    SVCall_Handler,
    0, 0,   /* Reserved */
    PendSV_Handler,
    SysTick_Handler,                   
    WWDG_IRQHandler,          
    0,  /* PVM - NA for STM32C011xx */
    RTC_IRQHandler,
    FLASH_IRQHandler,
    0,  /* RCC/CRS - NA for STM32C011xx */
    EXTI0_1_IRQHandler,
    EXTI2_3_IRQHandler,
    EXTI4_15_IRQHandler,
    0,  /* USB - NA for STM32C011xx */
    DMA1_Channel1_IRQHandler,
    DMA1_Channel2_3_IRQHandler,
    DMAMUX_IRQHandler,
    ADC_IRQHandler,
    TIM1_BRK_UP_TRG_COM_IRQHandler,
    TIM1_CC_IRQHandler,
    0,  /* TIM2 - NA for STM32C011xx */
    TIM3_IRQHandler,
    0, 0,   /* Reserved */
    TIM14_IRQHandler,
    0,  /* TIM15 - NA for STM32C011xx */
    TIM16_IRQHandler,
    TIM17_IRQHandler,
    I2C1_IRQHandler,
    0,  /* I2C2 - NA for STM32C011xx */
    SPI1_IRQHandler,
    0,  /* SPI2 - NA for STM32C011xx */
    USART1_IRQHandler,
    USART2_IRQHandler,
    0,  /* FDCAN_IT0 - NA for STM32C011xx */
    0,  /* FDCAN_IT1 - NA for STM32C011xx */
};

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
    const unsigned long *src;
    unsigned long *dst;

    /* Copy .data from flash (LMA, _sidata) to RAM (VMA, _sdata till _edata). */
    src = &_sidata;
    dst = &_sdata;
    while (dst != &_edata) {
        *dst++ = *src++;
    }

    /* Zero-initialize .bss in RAM. */
    dst = &_sbss;
    while (dst != &_ebss) {
        *dst++ = 0;
    }

    /* Jump to the user's initialisation code. */
    main();

    /* If main() returns, loop forever. */
    system_halt();
}
