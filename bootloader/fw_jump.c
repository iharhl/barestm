#include "device.h"
#include "system.h"
#include "rcc.h"
#include "usart.h"
#include "fw_jump.h"
#include "interrupts.h"

void fw_jump(const fw_handoff_t *handoff)
{
    if (handoff == 0) {
        system_halt();
    }

    /* Prevent an interrupt from running while the bootloader state is
       dismantled and the firmware vector table is installed. */
    irq_disable();

    const uint32_t msp  = handoff->initial_msp;
    const uint32_t addr = handoff->reset_handler;

    /* Disable SysTick timer and interrupt, clear the register and COUNTFLAG. */
    SYST_CSR = 0U;
    SYST_CVR = 0U;

    /* Clear pending SysTick and PendSV exceptions. */
    SCB_ICSR = SCB_ICSR_PENDSTCLR | SCB_ICSR_PENDSVCLR;

    /* Disable every NVIC IRQ and clear its pending bit. On Cortex-M0+
       a single 32-bit register covers all IRQs. */
    const uint32_t nvic_words =
        (STM32_IRQ_COUNT + NVIC_IRQS_PER_WORD - 1U) / NVIC_IRQS_PER_WORD;
    for (uint32_t i = 0U; i < nvic_words; i++) {
        NVIC_ICER[i] = NVIC_ALL_IRQS_MASK;
        NVIC_ICPR[i] = NVIC_ALL_IRQS_MASK;
    }

    /* Gate clocks for CRC (and USART, if it was started).
       Firmware re-inits anything it needs. */
    rcc_disable_crc_clock();
    usart_console_deinit();

    /* Remap vector table to the firmware image. */
    SCB_VTOR = FW_BASE;

    /* Complete the handoff without allowing an interrupt between the state
       changes. CONTROL=0 selects privileged Thread mode using MSP. The
       firmware startup code is responsible for re-enabling interrupts after
       runtime initialisation. */
    const uint32_t control = 0U;

    __asm__ volatile(
        "dsb\n\t"             /* Commit VTOR and peripheral writes. */
        "isb\n\t"             /* Flush the prefetch pipeline. */
        "msr msp, %0\n\t"     /* Install the validated stack. */
        "msr control, %2\n\t" /* Privileged Thread mode, use MSP. */
        "isb\n\t"             /* Apply the CONTROL stack-mode change. */
        "bx  %1\n\t"          /* Enter the firmware reset handler.
                                      Can use "mov pc, %1" alternative here. */
        : /* Output operands - empty as no return expected. */
        : "r"(msp), "r"(addr),
          "r"(control) /* Input operands - ('msp' in '%0', etc.). */
        : "memory");

    /* Should never reach here - the branch above does not return. */
    system_halt();
}
