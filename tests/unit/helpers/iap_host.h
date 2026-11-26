#ifndef IAP_HOST_H
#define IAP_HOST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "layout.h"

/*
 * Host fixture for bootloader/iap.c: flash stubs, the simulated
 * firmware slot, and helpers to queue an enter/version/image stream.
 * USART is helpers/usart_host.c; IAP wires ACK/image-stream hooks in
 * iap_host_reset().
 */

typedef struct {
    uint8_t *flash;
    const uint8_t *incoming;
    int erase_calls;
    int program_calls;
    int erase_calls_at_ack;
    bool unlock_ok;
    bool erase_ok;
    int program_ok;
    int fail_program_after;
    /* Chattering RX line before the erase ACK. */
    int drain_noise;
    uint32_t erase_min_page;
    uint32_t erase_max_page;
    uint32_t stk_csr;
    uint32_t stk_rvr;
    uint32_t stk_cvr;
} iap_host_t;

extern iap_host_t iap_host;

void iap_host_reset(void);
void iap_host_queue_version(const char *version);
void iap_host_queue_magic(void);
void iap_host_arm_incoming(const char *version);
void iap_host_arm_bytes(const uint8_t *data, size_t len);

#endif /* IAP_HOST_H */
