#include "device.h"
#include "system.h"
#include "crash_dump.h"
#include "rcc.h"
#include "crc.h"
#include "fw_verify.h"
#include "fw_jump.h"
#include "fw_iap.h"
#include "debug_log.h"

/*
 * Bootloader main - firmware verify + jump, with optional UART update.
 */
int main(void)
{
    fw_handoff_t handoff = { 0U, 0U };
    fw_status_t status;
#if BOOTLOADER_IAP_ENABLE
    int report_to_host = 0;
    int iap_forced     = 0;
#endif

    DEBUG_LOG_TEXT("BL: boot\r\n");

#if BOOTLOADER_IAP_ENABLE
    /* Firmware wrote IAP_REQUEST_MAGIC then reset. Honor it before dump report. */
    if (crash_dump_iap_requested()) {
        crash_dump_clear_iap_request();
        iap_forced = 1;
        DEBUG_LOG_TEXT("BL: iap request\r\n");
    }
#endif

    /* Pending SRAM dump from a prior fault: report if UART, then continue. */
    if (crash_dump_present()) {
        DEBUG_LOG_TEXT("BL: crash dump\r\n");
#if CRASH_DUMP_UART_ENABLE
        (void)crash_dump_uart_report(
            (const volatile crash_dump_t *)CRASH_DUMP_BASE);
#endif
        crash_dump_clear();
        DEBUG_LOG_FLUSH();
    }

    /* Init the CRC peripheral. */
    rcc_enable_crc_clock();
    crc_init();

#if BOOTLOADER_IAP_ENABLE
    /* Forced request: listen forever. Otherwise a short window. */
    if (iap_listen(iap_forced ? 0U : IAP_LISTEN_MS)) {
        status         = fw_verify(&handoff);
        report_to_host = (iap_update(status == FW_OK) == FW_OK);
    }
#endif

    for (;;) {
        DEBUG_LOG_TEXT("BL: verify fw\r\n");

        /* Verify newly programmed firmware image. */
        status = fw_verify(&handoff);

#if BOOTLOADER_IAP_ENABLE
        /* Second reply with the status of the new firmware. */
        if (report_to_host) {
            iap_report(status);
            report_to_host = 0;
        }
#endif

        /* On success - report and jump. Return is not expected. */
        if (status == FW_OK) {
            DEBUG_LOG_TEXT("BL: fw ok ");
            DEBUG_LOG_HEX32(handoff.initial_msp);
            DEBUG_LOG_TEXT(" ");
            DEBUG_LOG_HEX32(handoff.reset_handler);
            DEBUG_LOG_TEXT("\r\n");
            DEBUG_LOG_FLUSH();
            fw_jump(&handoff);
        }

        DEBUG_LOG_TEXT("BL: fail ");
        DEBUG_LOG_HEX32((uint32_t)status);
        DEBUG_LOG_TEXT("\r\n");
        DEBUG_LOG_FLUSH();

        /* No bootable image: wait for another update, or halt. */
#if BOOTLOADER_IAP_ENABLE
        if (iap_listen(0U)) { /* timeout_ms == 0: wait forever */
            report_to_host = (iap_update(0) == FW_OK);
        }
#else
        system_halt();
#endif
    }
}
