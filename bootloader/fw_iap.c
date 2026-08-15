#include "stm32c011xx.h"
#include "interrupts.h"
#include "flash.h"
#include "usart.h"
#include "fw_iap.h"
#include "debug_log.h"
#include <stdint.h>

/* 1 ms tick at SYSTEM_CORE_CLOCK_HZ (12 MHz HSISYS reset clock). */
#define IAP_SYSTICK_RELOAD  ((SYSTEM_CORE_CLOCK_HZ / 1000U) - 1U)
#define IAP_BYTE_TIMEOUT_MS 500U /* 87 us/byte at 115200 */

_Static_assert(IAP_SYSTICK_RELOAD <= 0x00FFFFFFU, "SysTick reload is 24-bit");

static void iap_systick_start(void)
{
    SYST_CSR = 0U;
    SYST_RVR = IAP_SYSTICK_RELOAD;
    SYST_CVR = 0U;
    SYST_CSR = SYST_CSR_ENABLE | SYST_CSR_CLKSOURCE;
}

static void iap_systick_stop(void)
{
    SYST_CSR = 0U;
    SYST_CVR = 0U;
}

static int iap_match_magic(uint32_t *matched, uint8_t byte)
{
    const uint8_t magic[4] = { (uint8_t)FW_MAGIC, (uint8_t)(FW_MAGIC >> 8),
                               (uint8_t)(FW_MAGIC >> 16),
                               (uint8_t)(FW_MAGIC >> 24) };

    if (byte != magic[*matched]) {
        *matched = 0U;
        if (byte != magic[0]) {
            return 0;
        }
    }

    (*matched)++;
    return *matched == 4U;
}

int iap_listen(uint32_t timeout_ms)
{
    uint32_t matched = 0U;
    uint32_t elapsed = 0U;

    if (timeout_ms != 0U) {
        iap_systick_start();
    }

    for (;;) {
        uint8_t byte               = 0U;
        const usart_rx_status_t rx = usart_read_byte(&byte);

        if (rx == USART_RX_DATA && iap_match_magic(&matched, byte)) {
            iap_systick_stop();
            return 1;
        }

        if (timeout_ms == 0U) {
            continue;
        }

        if ((SYST_CSR & SYST_CSR_COUNTFLAG) != 0U) {
            elapsed++;
            if (elapsed >= timeout_ms) {
                iap_systick_stop();
                return 0;
            }
        }
    }
}

static int iap_read_byte(uint8_t *out, uint32_t timeout_ms)
{
    uint32_t elapsed = 0U;
    uint8_t byte     = 0U;

    for (;;) {
        if (usart_read_byte(&byte) == USART_RX_DATA) {
            *out = byte;
            return 1;
        }

        if ((SYST_CSR & SYST_CSR_COUNTFLAG) != 0U) {
            elapsed++;
            if (elapsed >= timeout_ms) {
                return 0;
            }
        }
    }
}

static int iap_read_word(uint32_t *out)
{
    uint32_t word = 0U;
    uint8_t byte;

    for (uint8_t i = 0U; i < 4U; i++) {
        if (!iap_read_byte(&byte, IAP_BYTE_TIMEOUT_MS)) {
            return 0;
        }
        word |= (uint32_t)byte << (8U * i);
    }

    *out = word;
    return 1;
}

static int iap_read_dword(uint32_t *lo, uint32_t *hi)
{
    return iap_read_word(lo) && iap_read_word(hi);
}

static void iap_nak(fw_status_t status)
{
    (void)usart_write_byte(IAP_NAK, 0U);
    (void)usart_write_byte((uint8_t)status, 0U);
    (void)usart_flush(0U);
}

static fw_status_t iap_fail(fw_status_t status, int flash_held)
{
    if (flash_held != 0) {
        flash_lock();
        irq_enable();
    }
    iap_nak(status);
    iap_systick_stop();
    return status;
}

static void iap_drain_rx(void)
{
    uint8_t byte;
    uint32_t idle_ms = 0U;

    while (idle_ms < 5U) {
        if (usart_read_byte(&byte) == USART_RX_DATA) {
            idle_ms = 0U;
        } else if ((SYST_CSR & SYST_CSR_COUNTFLAG) != 0U) {
            idle_ms++;
        }
    }
}

static int iap_parse_major(const char version[IAP_VERSION_LEN], unsigned *major)
{
    unsigned i = 0U;
    unsigned m = 0U;

    if (version == 0 || major == 0) {
        return 0;
    }

    while (i < IAP_VERSION_LEN && version[i] >= '0' && version[i] <= '9') {
        m = m * 10U + (unsigned)(version[i] - '0');
        i++;
    }

    if (i == 0U) {
        return 0;
    }

    *major = m;
    return 1;
}

/* Version compatibility check against the installed footer. */
static int iap_major_accepted(unsigned want)
{
    const fw_footer_t *footer = (const fw_footer_t *)FW_FOOTER;
    unsigned have             = 0U;

    if (!iap_parse_major(footer->version, &have)) {
        return 1;
    }

    return want >= have;
}

fw_status_t iap_update(int slot_ok)
{
    char incoming[IAP_VERSION_LEN];
    unsigned want = 0U;

    DEBUG_LOG_TEXT("BL: iap\r\n");

    iap_systick_start();

    /* Get version of the incoming firmware. */
    for (unsigned i = 0U; i < IAP_VERSION_LEN; i++) {
        uint8_t byte = 0U;

        if (!iap_read_byte(&byte, IAP_BYTE_TIMEOUT_MS)) {
            return iap_fail(FW_ERR_TIMEOUT, 0);
        }
        incoming[i] = (char)byte;
    }

    /* Parse incoming version. */
    if (!iap_parse_major(incoming, &want)) {
        return iap_fail(FW_ERR_VERSION, 0);
    }

    /* If installed firmware is valid - check for version compatibility. */
    if (slot_ok && !iap_major_accepted(want)) {
        return iap_fail(FW_ERR_VERSION, 0);
    }

    irq_disable();

    /* Unlock flash and erase installed firmware. */
    if (!flash_unlock() || !flash_erase_firmware()) {
        return iap_fail(FW_ERR_FLASH, 1);
    }

    /* Prep the USART. */
    iap_drain_rx();
    (void)usart_write_byte(IAP_ACK, 0U);
    (void)usart_flush(0U);

    /* Receive new firmware and write it to flash. */
    for (uint32_t offset = 0U; offset < FW_SIZE; offset += 8U) {
        uint32_t lo;
        uint32_t hi;

        if (!iap_read_dword(&lo, &hi)) {
            return iap_fail(FW_ERR_TIMEOUT, 1);
        }
        if (!flash_program_dword(FW_BASE + offset, lo, hi)) {
            return iap_fail(FW_ERR_FLASH, 1);
        }
    }

    flash_lock();
    irq_enable();
    iap_systick_stop();
    return FW_OK;
}

void iap_report(fw_status_t status)
{
    if (status != FW_OK) {
        iap_nak(status);
        return;
    }

    (void)usart_write_byte(IAP_ACK, 0U);
    (void)usart_flush(0U);
}
