#include "device.h"
#include "system.h"
#include "bootdata.h"
#include "crash_dump.h"
#include "rcc.h"
#include "crc.h"
#include "verify.h"
#include "jump.h"
#include "iap.h"
#include "log.h"
#include "usart.h"

/*
 * Bootloader main - firmware verify + jump, with optional UART update.
 */
int main(void)
{
    fw_handoff_t handoff = { 0U, 0U };
    fw_status_t status;
#ifdef BL_IAP_ENABLED
    bool report_to_host = false;
    bool iap_forced     = false;
#endif

#if defined(BL_IAP_ENABLED) || defined(LOG_USART_ENABLED) || \
    defined(CRASH_DUMP_UART_ENABLED)
    /* IAP, the USART log and crash reports share the console. */
    (void)usart_console_init(CONSOLE_USART_BRR);
#endif

    LOG_TEXT("BL: boot\r\n");

#ifdef BL_IAP_ENABLED
    /* Check if firmware wrote BOOTDATA_IAP_MAGIC before reset. */
    if (bootdata_iap_consume()) {
        iap_forced = true;
        LOG_TEXT("BL: iap request\r\n");
    }
#endif

    /* Pending SRAM dump from a prior fault: report if UART, then continue. */
    if (crash_dump_present()) {
        LOG_TEXT("BL: crash dump\r\n");
#ifdef CRASH_DUMP_UART_ENABLED
        (void)crash_dump_uart_report(&BOOTDATA->crash, bootdata_reset_cause());
#endif
        crash_dump_clear();
        LOG_FLUSH();
    }

    /* Init the CRC peripheral. */
    rcc_enable_crc_clock();
    crc_init();

#ifdef BL_IAP_ENABLED
    /* Listen forever on forced request, otherwise a short window. */
    if (iap_listen(iap_forced ? 0U : IAP_LISTEN_MS)) {
        status         = fw_verify(&handoff);
        report_to_host = (iap_update(status == FW_OK) == FW_OK);
    }
#endif

    for (;;) {
        LOG_TEXT("BL: verify fw\r\n");

        /* Verify newly programmed firmware image. */
        status = fw_verify(&handoff);

#ifdef BL_IAP_ENABLED
        /* Second reply with the status of the new firmware. */
        if (report_to_host) {
            iap_report(status);
            report_to_host = false;
        }
#endif

        /* On success - log and jump. Return is not expected. */
        if (status == FW_OK) {
            LOG_TEXT("BL: fw ok ");
            LOG_HEX32(handoff.initial_msp);
            LOG_TEXT(" ");
            LOG_HEX32(handoff.reset_handler);
            LOG_TEXT("\r\n");
            LOG_FLUSH();
            fw_jump(&handoff);
        }

        LOG_TEXT("BL: fail ");
        LOG_HEX32((uint32_t)status);
        LOG_TEXT("\r\n");
        LOG_FLUSH();

        /* No bootable image: wait for another update, or halt. */
#ifdef BL_IAP_ENABLED
        if (iap_listen(0U)) { /* timeout_ms == 0: wait forever */
            report_to_host = (iap_update(false) == FW_OK);
        }
#else
        system_halt();
#endif
    }
}
