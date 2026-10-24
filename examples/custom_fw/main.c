/*
 * Example: barestm::startup with a consumer-owned linker script, plus
 * opt-in debug logging via barestm::log_usart.
 *
 * The package supplies the vector table, isr_reset, C runtime, and crash
 * dump. FLASH/RAM layout comes from this directory's linker.ld (passed to
 * barestm_target_image), not from barestm::firmware_handoff or
 * barestm::firmware_direct.
 */

#include "log.h"
#include "system.h"
#include "usart.h"

int main(void)
{
    (void)usart_console_init(CONSOLE_USART_BRR);
    LOG_TEXT("FW: custom fw\r\n");
    LOG_HEX32(0xBABAFAFAU);
    LOG_TEXT("\r\n");
    LOG_FLUSH();

    system_halt();
}
