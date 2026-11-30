#include "iap_host.h"

#include <stdlib.h>
#include <string.h>

#include "unity.h"

#include "flash.h"
#include "iap.h"
#include "fw_image.h"
#include "device.h"
#include "usart_host.h"

iap_host_t iap_host;

static uint8_t *slot_buf;
static uint8_t *incoming_buf;
static const uint8_t *stream_src;
static size_t pending_len;
static size_t stream_pos;
static size_t stream_len;

/* Allocate *buf (FW_SIZE bytes) on first use and return it. */
static uint8_t *ensure_buf(uint8_t **buf)
{
    /*
     * Allocate on heap, not BSS as two FW_SIZE arrays trigger
     * large-BSS warning.
     */
    if (*buf == 0) {
        *buf = malloc(FW_SIZE);
        TEST_ASSERT_NOT_NULL(*buf);
    }
    return *buf;
}

/* TX hook: on ACK, record the erase count and release the queued image. */
static void iap_on_tx_byte(uint8_t byte)
{
    if (byte != IAP_ACK) {
        return;
    }
    if (iap_host.erase_calls_at_ack < 0) {
        iap_host.erase_calls_at_ack = iap_host.erase_calls;
    }
    /* Host waits for the erase ACK before sending the image. */
    if (pending_len != 0U) {
        stream_len  = pending_len;
        stream_pos  = 0U;
        pending_len = 0U;
    }
}

/* RX-empty hook: advance the fake SysTick by one tick. */
static void iap_on_rx_empty(void)
{
    iap_host.stk_csr |= STK_CSR_COUNTFLAG;
}

/* RX source: next byte of the host stream, or drain noise until the ACK. */
static usart_rx_status_t iap_rx_more(uint8_t *byte)
{
    if (stream_pos >= stream_len) {
        /* Noise stops once the ACK is on the wire (tx_len != 0). */
        if (iap_host.drain_noise && usart_host.tx_len == 0U) {
            iap_host.stk_csr |= STK_CSR_COUNTFLAG;
            if (byte == 0) {
                return USART_RX_ERROR;
            }
            *byte = 0x55U;
            return USART_RX_DATA;
        }
        return USART_RX_EMPTY;
    }
    if (byte == 0) {
        stream_pos++;
        return USART_RX_ERROR;
    }
    *byte = stream_src[stream_pos++];
    return USART_RX_DATA;
}

void iap_host_reset(void)
{
    uint8_t *flash = ensure_buf(&slot_buf);

    memset(&iap_host, 0, sizeof(iap_host));
    iap_host.flash = flash;
    memset(flash, FLASH_ERASED_BYTE, FW_SIZE);
    stream_src                  = 0;
    pending_len                 = 0U;
    stream_len                  = 0U;
    stream_pos                  = 0U;
    iap_host.erase_calls_at_ack = -1;
    iap_host.unlock_ok          = true;
    iap_host.erase_ok           = true;
    iap_host.program_ok         = 1;
    iap_host.fail_program_after = -1;
    iap_host.erase_min_page     = 0xFFFFFFFFU;
    iap_host.erase_max_page     = 0U;

    usart_host_reset();
    usart_host.on_tx_byte  = iap_on_tx_byte;
    usart_host.on_rx_empty = iap_on_rx_empty;
    usart_host.rx_more     = iap_rx_more;
}

void iap_host_queue_version(const char *version)
{
    char field[FW_VERSION_SIZE];

    fw_image_encode_version(field, version);
    usart_host_queue_rx((const uint8_t *)field, FW_VERSION_SIZE);
}

void iap_host_queue_magic(void)
{
    uint8_t magic[4] = { (uint8_t)FW_MAGIC, (uint8_t)(FW_MAGIC >> 8),
                         (uint8_t)(FW_MAGIC >> 16), (uint8_t)(FW_MAGIC >> 24) };
    usart_host_queue_rx(magic, 4);
}

void iap_host_arm_bytes(const uint8_t *data, size_t len)
{
    stream_src        = data;
    pending_len       = len;
    iap_host.incoming = data;
}

void iap_host_arm_incoming(const char *version)
{
    uint8_t *buf = ensure_buf(&incoming_buf);

    fw_image_install_valid_at(buf, 256, version, (uintptr_t)iap_host.flash);
    iap_host_arm_bytes(buf, FW_SIZE);
}

bool flash_unlock(void)
{
    return iap_host.unlock_ok;
}

void flash_lock(void) {}

bool flash_erase_page(uint32_t page)
{
    const uint32_t fw_page0 = FW_START_PAGE;

    if (page < fw_page0 || page >= FLASH_PAGE_COUNT) {
        return false;
    }
    if (page < iap_host.erase_min_page) {
        iap_host.erase_min_page = page;
    }
    if (page > iap_host.erase_max_page) {
        iap_host.erase_max_page = page;
    }
    if (page == fw_page0) {
        iap_host.erase_calls++;
        if (!iap_host.erase_ok) {
            return false;
        }
        memset(iap_host.flash, FLASH_ERASED_BYTE, FW_SIZE);
    }
    return iap_host.erase_ok;
}

bool flash_program(uint32_t addr, const uint8_t buf[FLASH_PROGRAM_SIZE])
{
    iap_host.program_calls++;
    if (!iap_host.program_ok) {
        return false;
    }
    if (iap_host.fail_program_after >= 0 &&
        iap_host.program_calls > iap_host.fail_program_after) {
        return false;
    }
    uint32_t offset = addr - (uint32_t)(uintptr_t)iap_host.flash;
    if (offset + FLASH_PROGRAM_SIZE > FW_SIZE) {
        return false;
    }
    memcpy(iap_host.flash + offset, buf, FLASH_PROGRAM_SIZE);
    return true;
}
