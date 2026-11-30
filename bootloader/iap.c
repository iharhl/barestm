#include "device.h"
#include "interrupts.h"
#include "flash.h"
#include "usart.h"
#include "iap.h"
#include "log.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

_Static_assert(IAP_SYSTICK_RELOAD <= STK_RVR_MAX, "SysTick reload is 24-bit");
_Static_assert((FW_SIZE % FLASH_PROGRAM_SIZE) == 0U,
               "IAP programs the firmware slot in FLASH_PROGRAM_SIZE granules");
_Static_assert((BL_SIZE % FLASH_PROGRAM_SIZE) == 0U,
               "First firmware program address stays granule-aligned");

/*
 * SysTick is the 1 ms timebase for the IAP timeouts. IAP uses loops to poll,
 * interrupts are not used.
 *
 * DWT cycle counter is not used: Cortex-M0+ has no DWT and its cycle precision
 * is not needed in this context.
 */
static void iap_systick_start(void)
{
    STK_CSR = 0U;
    STK_RVR = IAP_SYSTICK_RELOAD;
    STK_CVR = 0U;
    STK_CSR = STK_CSR_ENABLE | STK_CSR_CLKSOURCE;
}

/* Stop SysTick and clear its counter. */
static void iap_systick_stop(void)
{
    STK_CSR = 0U;
    STK_CVR = 0U;
}

/*
 * Feed one byte to the enter-magic matcher. *matched counts the bytes matched
 * so far. Returns true once all FW_MAGIC_SIZE bytes matched.
 */
static bool iap_match_magic(uint32_t *matched, uint8_t byte)
{
    const uint8_t magic[FW_MAGIC_SIZE] = { (uint8_t)FW_MAGIC,
                                           (uint8_t)(FW_MAGIC >> 8),
                                           (uint8_t)(FW_MAGIC >> 16),
                                           (uint8_t)(FW_MAGIC >> 24) };

    if (byte != magic[*matched]) {
        *matched = 0U;
        if (byte != magic[0]) {
            return false;
        }
    }

    (*matched)++;
    return *matched == FW_MAGIC_SIZE;
}

bool iap_listen(uint32_t timeout_ms)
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
            return true;
        }

        if (timeout_ms == 0U) {
            continue;
        }

        if ((STK_CSR & STK_CSR_COUNTFLAG) != 0U) {
            elapsed++;
            if (elapsed >= timeout_ms) {
                iap_systick_stop();
                return false;
            }
        }
    }
}

/*
 * Wait up to timeout_ms for one byte. Needs SysTick running. Returns false on
 * timeout.
 */
static bool iap_read_byte(uint8_t *out, uint32_t timeout_ms)
{
    uint32_t elapsed = 0U;
    uint8_t byte     = 0U;

    for (;;) {
        if (usart_read_byte(&byte) == USART_RX_DATA) {
            *out = byte;
            return true;
        }

        if ((STK_CSR & STK_CSR_COUNTFLAG) != 0U) {
            elapsed++;
            if (elapsed >= timeout_ms) {
                return false;
            }
        }
    }
}

/*
 * Read one FLASH_PROGRAM_SIZE granule from the host. Returns false on timeout.
 */
static bool iap_read_granule(uint8_t buf[FLASH_PROGRAM_SIZE])
{
    for (uint8_t i = 0U; i < FLASH_PROGRAM_SIZE; i++) {
        if (!iap_read_byte(&buf[i], IAP_BYTE_TIMEOUT_MS)) {
            return false;
        }
    }
    return true;
}

/* Send NAK and the status byte to the host and flush. */
static void iap_nak(fw_status_t status)
{
    (void)usart_write_byte(IAP_NAK, 0U);
    (void)usart_write_byte((uint8_t)status, 0U);
    (void)usart_flush(0U);
}

/*
 * End a transfer with status: relock flash and re-enable IRQs if flash_held,
 * NAK the host, stop SysTick. Returns status.
 */
static fw_status_t iap_fail(fw_status_t status, bool flash_held)
{
    if (flash_held) {
        flash_lock();
        irq_enable();
    }
    iap_nak(status);
    iap_systick_stop();
    return status;
}

/*
 * Drops stale bytes on the wire until the RX line has been quiet for
 * IAP_DRAIN_MS.
 *
 * Capped at IAP_DRAIN_MAX_MS: a chattering line (noise, or a host
 * streaming without waiting for the ACK) must not block forever.
 */
static void iap_drain_rx(void)
{
    uint8_t byte;
    uint32_t idle_ms  = 0U;
    uint32_t total_ms = 0U;

    while (idle_ms < IAP_DRAIN_MS && total_ms < IAP_DRAIN_MAX_MS) {
        const usart_rx_status_t rx = usart_read_byte(&byte);
        const bool tick            = (STK_CSR & STK_CSR_COUNTFLAG) != 0U;

        if (rx == USART_RX_DATA) {
            idle_ms = 0U;
        } else if (tick) {
            idle_ms++;
        }
        if (tick) {
            total_ms++;
        }
    }
}

/*
 * Parse the leading decimal digits of version into *major. Returns false if
 * there are none.
 */
static bool iap_parse_major(const char version[FW_VERSION_SIZE],
                            unsigned *major)
{
    unsigned i = 0U;
    unsigned m = 0U;

    if (version == 0 || major == 0) {
        return false;
    }

    while (i < FW_VERSION_SIZE && version[i] >= '0' && version[i] <= '9') {
        m = m * 10U + (unsigned)(version[i] - '0');
        i++;
    }

    if (i == 0U) {
        return false;
    }

    *major = m;
    return true;
}

/* Version compatibility check against the installed footer. */
static bool iap_major_accepted(unsigned want)
{
    const fw_footer_t *footer = (const fw_footer_t *)FW_FOOTER_BASE;
    unsigned have             = 0U;

    if (!iap_parse_major(footer->version, &have)) {
        return true;
    }

    return want >= have;
}

/* Erase every firmware-slot page. Returns false on the first failed erase. */
static bool iap_erase_fw(void)
{
    for (uint32_t page = FW_START_PAGE; page < FLASH_PAGE_COUNT; page++) {
        if (!flash_erase_page(page)) {
            return false;
        }
    }
    return true;
}

/* Program one granule at addr, refusing addresses outside the firmware slot. */
static bool iap_program_granule(uintptr_t addr, const uint8_t *buf)
{
    if ((addr < (uintptr_t)FW_BASE) ||
        (addr + FLASH_PROGRAM_SIZE) > ((uintptr_t)FW_BASE + FW_SIZE)) {
        return false;
    }
    return flash_program((uint32_t)addr, buf);
}

fw_status_t iap_update(bool slot_ok)
{
    char incoming[FW_VERSION_SIZE];
    unsigned want = 0U;

    LOG_TEXT("BL: iap\r\n");

    iap_systick_start();

    /* Get version of the incoming firmware. */
    for (unsigned i = 0U; i < FW_VERSION_SIZE; i++) {
        uint8_t byte = 0U;

        if (!iap_read_byte(&byte, IAP_BYTE_TIMEOUT_MS)) {
            return iap_fail(FW_ERR_TIMEOUT, false);
        }
        incoming[i] = (char)byte;
    }

    /* Parse incoming version. */
    if (!iap_parse_major(incoming, &want)) {
        return iap_fail(FW_ERR_VERSION, false);
    }

    /* If installed firmware is valid - check for version compatibility. */
    if (slot_ok && !iap_major_accepted(want)) {
        return iap_fail(FW_ERR_VERSION, false);
    }

    irq_disable();

    /* Unlock flash and erase installed firmware. */
    if (!flash_unlock() || !iap_erase_fw()) {
        return iap_fail(FW_ERR_FLASH, true);
    }

    /* Prep the USART. */
    iap_drain_rx();
    (void)usart_write_byte(IAP_ACK, 0U);
    (void)usart_flush(0U);

    /* Receive new firmware and write it to flash. */
    uint8_t granule[FLASH_PROGRAM_SIZE];

    for (uint32_t offset = 0U; offset < FW_SIZE; offset += FLASH_PROGRAM_SIZE) {
        if (!iap_read_granule(granule)) {
            return iap_fail(FW_ERR_TIMEOUT, true);
        }
        if (!iap_program_granule(FW_BASE + offset, granule)) {
            return iap_fail(FW_ERR_FLASH, true);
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
