#include "stm32c011xx.h"
#include "system.h"
#include "crash_dump.h"
#include "rcc.h"
#include "crc.h"
#include "fw_verify.h"
#include "fw_jump.h"

/*
 * Bootloader main - firmware verification + jump.
 *
 * BOOT SEQUENCE (called from Reset_Handler after .data/.bss init):
 * 1. Enable CRC peripheral clock via RCC.
 * 2. Initialise CRC unit.
 * 3. Validate firmware image.
 * 4. Jump to firmware main or enter the idle loop.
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

    /* A crash dump left over from a previous run (bootloader or firmware
       fault) survives reset in the reserved SRAM region. Stop here so an
       attached debugger can inspect it at 0x20000000. The magic is cleared
       first so this halts only once per dump. */
    if (crash_dump_present()) {
        crash_dump_clear();
        system_halt();
    }

    /* Enable the CRC peripheral clock gate. */
    rcc_enable_crc_clock();

    /* Initialise the CRC unit. */
    crc_init();

    /* Validate the firmware image.
       If the image passes all checks, transfer control to the
       firmware and never return. */
    if (fw_verify(&handoff)) {
        fw_jump(&handoff);
    }

    /* Recovery mode - stay here until a watchdog reset or a
       debugger re-flashes the firmware and resets the device. */
    system_halt();
}
