#ifndef IAP_H
#define IAP_H

#include <stdbool.h>

#include "verify.h"

/* In-application programming over the console UART. */

#define IAP_ACK             0x4BU /* 'K' */
#define IAP_NAK             0x4EU /* 'N' */
#define IAP_LISTEN_MS       200U
#define IAP_TICK_HZ         1000U
#define IAP_SYSTICK_RELOAD  ((SYSTEM_CORE_CLOCK_HZ / IAP_TICK_HZ) - 1U)
#define IAP_BYTE_TIMEOUT_MS 500U /* 87 us/byte at 115200 */
#define IAP_DRAIN_MS        5U
#define IAP_DRAIN_MAX_MS    100U

/*
 * Poll the console UART for the 4-byte enter magic.
 * timeout_ms == 0 waits forever.
 * Returns true if the magic matched.
 */
bool iap_listen(uint32_t timeout_ms);

/*
 * Run one IAP transfer: version check, erase, receive, program.
 * slot_ok skips the version check when the installed image is not trusted.
 * Returns FW_OK after successful programming.
 *
 * NOTE: caller should still verify the complete image and send another ACK
 * to the host.
 */
fw_status_t iap_update(bool slot_ok);

/* Tell the host the post-program verify result (ACK or NAK + status). */
void iap_report(fw_status_t status);

#endif /* IAP_H */
