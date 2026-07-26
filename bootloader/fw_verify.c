#include "stm32c011xx.h"
#include "fw_footer.h"
#include "crc.h"

/*
 * Maximum allowed firmware image size.
 *
 * The firmware image starts at FW_BASE and extends to the end of the
 * firmware region, leaving room for the footer.
 *
 * This prevents reading past the end of the flash array during CRC.
 */
#define FW_IMAGE_MAX  (FW_SIZE - FW_FOOTER_SIZE)


int fw_verify(void)
{
    const volatile fw_footer_t *footer;
    const volatile uint8_t *payload;
    uint32_t msp;
    uint32_t reset;
    uint32_t computed;

    /* Read the firmware footer from flash.
       The pointer is volatile because flash is a non-volatile medium
       and the compiler must not cache the read across retries. */
    footer = (const volatile fw_footer_t *)FW_FOOTER;

    /* Reject if magic number is missing (no image present or
       flash is erased). */
    if (footer->magic != FW_MAGIC) {
        return 0;
    }

    /* Reject if size is out of bounds.
       The vector table needs at least the initial MSP and the reset
       handler entries (8 bytes). Smaller image has no valid vector
       table to jump to. */
    if (footer->image_size < 8 || footer->image_size > FW_IMAGE_MAX) {
        return 0;
    }

    /* Reject if the footer version is not one the bootloader accepts.
       Placeholder policy: currently accepts every version. */
    if (!FW_VERSION_ACCEPT(footer->version)) {
        return 0;
    }

    /* Read the firmware's vector table entry 0 (initial MSP) and
       entry 1 (reset handler) from the start of the image. */
    msp = (uint32_t)*(const volatile uint32_t *)FW_BASE;
    reset = (uint32_t)*(const volatile uint32_t *)(FW_BASE + 4);

    /* The initial stack pointer must point into SRAM. */
    if (msp < SRAM_BASE || msp > SRAM_BASE + SRAM_SIZE) {
        return 0;
    }

    /* The reset handler must be Thumb code (bit 0 set). */
    if ((reset & 0x01U) == 0) {
        return 0;
    }

    /* The reset handler's target must lie inside the firmware image. */
    if ((reset & ~0x01U) < (uint32_t)FW_BASE ||
        (reset & ~0x01U) >= (uint32_t)FW_BASE + footer->image_size) {
        return 0;
    }

    /* Compute CRC-32 over the firmware image payload (vector table + code). */
    payload = (const volatile uint8_t *)FW_BASE;
    computed = crc_calculate((const uint8_t *)payload, footer->image_size);

    /* Validate CRC. A mismatch means the image has been corrupted
       or was not linked correctly. */
    return computed == footer->image_crc;
}
