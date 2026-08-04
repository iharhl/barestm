/*
 * Minimal startup for the test firmware image.
 *
 * This file provides an independent vector table and reset handler
 * for the stub_fw target. It follows the same pattern as the
 * bootloader's startup.c but is a separate compilation unit so the
 * two images have no symbol overlap.
 *
 * The stub_fw is linked at 0x08001000 (= FW_BASE), which is
 * where the bootloader remaps SCB_VTOR before jumping.
 */

extern int main(void);

#include "startup.h"
#include "system.h"

void Reset_Handler(void);
extern uint32_t _estack;

/*
 * Default handler - weak infinite loop.
 */
void __attribute__((weak)) Default_Handler(void)
{
    system_halt();
}

/* Weak aliases for the six system exceptions (Cortex-M0+). */
void __attribute__((weak, alias("Default_Handler"))) NMI_Handler(void);
void __attribute__((weak, alias("Default_Handler"))) HardFault_Handler(void);
void __attribute__((weak, alias("Default_Handler"))) SVCall_Handler(void);
void __attribute__((weak, alias("Default_Handler"))) PendSV_Handler(void);
void __attribute__((weak, alias("Default_Handler"))) SysTick_Handler(void);

/*
 * Vector table, placed at the start of the stub_fw flash region
 * (0x08001000 = FW_BASE). It contains all 32 device IRQ slots even though
 * the test firmware does not install device-specific handlers.
 *
 * The bootloader's fw_jump() reads:
 *   - Entry 0 -> initial MSP
 *   - Entry 1 -> reset vector (Reset_Handler)
 * Unhandled system exceptions and valid device IRQs map to Default_Handler.
 * NMI and HardFault are overridden by common/crash_dump.c.
 */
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

    /* IRQ0-IRQ31: valid slots default to the test firmware halt path. */
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, /* IRQ1: PVM - NA for STM32C011xx */
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, /* IRQ4: RCC/CRS - NA for STM32C011xx */
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, /* IRQ8: USB - NA for STM32C011xx */
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, /* IRQ15: TIM2 - NA for STM32C011xx */
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, { .stack_pointer = 0U }, /* Reserved */
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, /* IRQ20: TIM15 - NA for STM32C011xx */
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, /* IRQ24: I2C2 - NA for STM32C011xx */
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, /* IRQ26: SPI2 - NA for STM32C011xx */
    { .handler = Default_Handler },
    { .handler = Default_Handler },
    { .stack_pointer = 0U }, /* IRQ29: USART3/4 - NA for STM32C011xx */
    { .stack_pointer = 0U }, /* IRQ30: FDCAN_IT0 - NA for STM32C011xx */
    { .stack_pointer = 0U }, /* IRQ31: FDCAN_IT1 - NA for STM32C011xx */
};

_Static_assert(
    sizeof(__isr_vector) / sizeof(__isr_vector[0]) ==
        STM32C011_VECTOR_COUNT,
    "stub firmware vector table must contain exactly 48 entries");

/*
 * Reset_Handler - initialise C environment, then call main().
 * This is the firmware entry point after the bootloader jumps here.
 */
void Reset_Handler(void)
{
    runtime_init();
    startup_enable_interrupts();

    /* Enter the test firmware's main(). */
    main();

    /* If main() returns, loop here. */
    system_halt();
}
