#include "stm32c011xx.h"
#include "system.h"
#include "crash_dump.h"
#include "rcc.h"
#include "crc.h"
#include "fw_verify.h"
#include "fw_jump.h"
#include "debug_log.h"

/*
 * Bootloader main - firmware verification + jump.
 *
 * CLOCK CONFIGURATION:
 *   After reset, STM32C011 runs from HSI48 through HSISYS with HSIDIV=/4,
 *   giving a 12 MHz core clock. Flash latency is 0 (correct for ≤24 MHz).
 *   The bootloader does not change this clock configuration. Firmware that
 *   needs a different clock must configure it after taking over.
 *
 * RECOVERY MODE:
 *   When the firmware image is absent, corrupted, or has a CRC
 *   mismatch, the bootloader enters a low-power WFI (Wait For
 *   Interrupt) loop. A new firmware image can be flashed
 *   and the MCU reset to attempt boot again. This prevents
 *   bricking - the device never jumps to invalid code.
 */
int main(void)
{
    fw_handoff_t handoff = { 0U, 0U };

    DEBUG_LOG_TEXT("BL: boot\r\n");

    /* Pending SRAM dump from a prior fault: retry UART if enabled, then halt. */
    if (crash_dump_present()) {
        DEBUG_LOG_TEXT("BL: crash dump\r\n");
#if STM32C011_CRASH_DUMP_UART_ENABLE
        if (crash_dump_uart_report(
                (const volatile crash_dump_t *)CRASH_DUMP_BASE)) {
            crash_dump_clear();
        }
#else
        crash_dump_clear();
#endif
        DEBUG_LOG_FLUSH();
        system_halt();
    }

    /* Enable the CRC peripheral clock gate. */
    rcc_enable_crc_clock();

    /* Initialise the CRC unit. */
    crc_init();
    DEBUG_LOG_TEXT("BL: verify fw\r\n");

    /* Validate the firmware image.
       If the image passes all checks, transfer control to the
       firmware and never return. */
    if (fw_verify(&handoff)) {
        DEBUG_LOG_TEXT("BL: fw ok ");
        DEBUG_LOG_HEX32(handoff.initial_msp);
        DEBUG_LOG_TEXT(" ");
        DEBUG_LOG_HEX32(handoff.reset_handler);
        DEBUG_LOG_TEXT("\r\n");

        /* Firmware startup reinitialises USART1, so do not leave the final
           diagnostic bytes in the transmit shift register. */
        DEBUG_LOG_FLUSH();
        fw_jump(&handoff);
    }

    /* Recovery mode - stay here until a debugger re-flashes the
       firmware and resets the device. */
    DEBUG_LOG_TEXT("BL: fail\r\n");
    DEBUG_LOG_FLUSH();
    system_halt();
}
