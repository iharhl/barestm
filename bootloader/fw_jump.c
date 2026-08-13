#include "stm32c011xx.h"
#include "system.h"
#include "rcc.h"
#include "fw_jump.h"
#include "interrupts.h"

#if CRASH_DUMP_UART_ENABLE || \
    (defined(BOOTLOADER_DEBUG_LOG_ENABLE) && BOOTLOADER_DEBUG_LOG_ENABLE)
#include "usart.h"
#endif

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
    SYST_CSR = 0;
    SYST_CVR = 0;

    /* Clear pending SysTick and PendSV exceptions. */
    SCB_ICSR = SCB_ICSR_PENDSTCLR | SCB_ICSR_PENDSVCLR;

    /* Disable all NVIC peripheral interrupts and clear their pending
       state. On Cortex-M0+ a single 32-bit register covers IRQ 0-31. */
    NVIC_ICER[0] = 0xFFFFFFFFU;
    NVIC_ICPR[0] = 0xFFFFFFFFU;

    /* Gate clocks for CRC (and USART, if it was started).
       Firmware re-inits anything it needs. */
    rcc_disable_crc_clock();
#if CRASH_DUMP_UART_ENABLE || \
    (defined(BOOTLOADER_DEBUG_LOG_ENABLE) && BOOTLOADER_DEBUG_LOG_ENABLE)
    usart_deinit();
#endif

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
