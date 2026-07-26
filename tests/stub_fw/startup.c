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

/* Linker symbols for .data and .bss boundaries. */
extern unsigned long _sdata, _edata, _sidata;
extern unsigned long _sbss, _ebss;
extern int main(void);
extern void _estack(void);

#include "system.h"

void Reset_Handler(void);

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
 * Vector table, placed at the start of the stub_fw's flash region
 * (0x08001000 = FW_BASE).
 *
 * The bootloader's fw_jump() reads:
 *   - Entry 0 -> initial MSP
 *   - Entry 1 -> reset vector (Reset_Handler)
 * All system exceptions map to Default_Handler. No device-specific
 * IRQ handlers are defined (they are not needed for the WFI test).
 */
__attribute__((section(".vectors")))
void (* const __isr_vector[])(void) = {
    &_estack,
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    0, 0, 0, 0, 0, 0, 0,
    SVCall_Handler,
    0, 0,
    PendSV_Handler,
    SysTick_Handler,
};

/*
 * Reset_Handler - initialise C environment, then call main().
 * This is the firmware entry point after the bootloader jumps here.
 */
void Reset_Handler(void)
{
    const unsigned long *src;
    unsigned long *dst;

    /* Copy .data from flash (LMA) to RAM (VMA). */
    src = &_sidata;
    dst = &_sdata;
    while (dst != &_edata) {
        *dst++ = *src++;
    }

    /* Zero-fill .bss in RAM. */
    dst = &_sbss;
    while (dst != &_ebss) {
        *dst++ = 0;
    }

    /* Enter the test firmware's main(). */
    main();

    /* If main() returns, loop here. */
    system_halt();
}
