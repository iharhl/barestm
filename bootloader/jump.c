#include "device.h"
#include "system.h"
#include "rcc.h"
#include "usart.h"
#include "jump.h"
#include "cpu.h"
#include "interrupts.h"

void fw_jump(const fw_handoff_t *handoff)
{
    if (handoff == 0) {
        system_panic();
    }

    /*
     * Prevent an interrupt from running while the bootloader state is
     * dismantled and the firmware vector table is installed.
     */
    irq_disable();

    const uint32_t msp  = handoff->initial_msp;
    const uint32_t addr = handoff->reset_handler;

    /* Disable and clear the SysTick timer. */
    STK_CSR = 0U;
    STK_CVR = 0U;

    /* Clear pending SysTick and PendSV exceptions. */
    SCB_ICSR = SCB_ICSR_PENDSTCLR | SCB_ICSR_PENDSVCLR;

    /* Disable every NVIC IRQ and clear its pending bit. */
    const uint32_t nvic_words =
        (STM32_IRQ_COUNT + NVIC_IRQS_PER_WORD - 1U) / NVIC_IRQS_PER_WORD;
    for (uint32_t i = 0U; i < nvic_words; i++) {
        NVIC_ICER[i] = NVIC_ALL_IRQS_MASK;
        NVIC_ICPR[i] = NVIC_ALL_IRQS_MASK;
    }

    /*
     * Gate clocks for CRC (and USART, if it was started).
     * Firmware re-inits anything it needs.
     */
    rcc_disable_crc_clock();
    usart_console_deinit();

    /* Remap vector table to the firmware image. */
    SCB_VTOR = FW_BASE;

    /*
     * Jump to the firmware image. Interrupts stay disabled; the firmware
     * startup code re-enables them after runtime initialization.
     */
    cpu_enter_image(msp, addr);
}
