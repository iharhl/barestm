#include "device.h"
#include "crc.h"
#include "verify.h"
#include "log.h"

#include <stdbool.h>

/*
 * True if handler is a Thumb address with a complete instruction in [code_base,
 * image_end).
 */
static bool fw_handler_address_valid(uint32_t handler,
                                     uint32_t code_base,
                                     uint32_t image_end)
{
    /* The handler must be Thumb code (bit 0 set). */
    if ((handler & 0x01U) == 0U) {
        return false;
    }

    /* The handler's target must lie inside the firmware image. */
    const uint32_t target = handler & ~0x01U;
    if (target < code_base || target >= image_end) {
        return false;
    }

    /* A Thumb handler must have a complete 16-bit instruction in the image. */
    return image_end - target >= FW_MIN_INSTR_SIZE;
}

/*
 * Check the image size, initial MSP and every populated vector of the image's
 * vector table.
 */
static fw_status_t fw_validate_ivt(const uint32_t *isr_vector,
                                   uint32_t image_base,
                                   uint32_t image_size)
{
    if (isr_vector == 0) {
        return FW_ERR_ARG_NULL;
    }

    if (image_size < FW_IMAGE_MIN_SIZE || image_size > FW_IMAGE_MAX_SIZE) {
        return FW_ERR_SIZE;
    }

    const uint32_t msp   = isr_vector[0];
    const uint32_t reset = isr_vector[1];

    /* Application stack starts after boot data + minimum exception headroom. */
    if (msp < (BOOTDATA_END + FW_MIN_STACK_SIZE) || msp > SRAM_END ||
        (msp & FW_STACK_ALIGN_MASK) != 0U) {
        return FW_ERR_IVT;
    }

    const uint32_t image_end = image_base + image_size;
    const uint32_t code_base = image_base + STM32_VECTOR_TABLE_SIZE;

    /* The reset vector must enter Thumb code after the complete vector table. */
    if (!fw_handler_address_valid(reset, code_base, image_end)) {
        return FW_ERR_IVT;
    }

    /* Every populated exception/IRQ vector must point into this image. */
    for (uint32_t i = FW_IVT_HEADER_WORDS; i < STM32_VECTOR_COUNT; i++) {
        if (isr_vector[i] != 0U &&
            !fw_handler_address_valid(isr_vector[i], code_base, image_end)) {
            return FW_ERR_IVT;
        }
    }

    return FW_OK;
}

fw_status_t fw_verify(fw_handoff_t *handoff)
{
    if (handoff == 0) {
        return FW_ERR_ARG_NULL;
    }
    handoff->initial_msp   = 0U;
    handoff->reset_handler = 0U;

    /* Read the firmware footer from flash. */
    const fw_footer_t *footer = (const fw_footer_t *)FW_FOOTER_BASE;

    /*
     * Reject if magic number is missing (no image present or
     * flash is erased).
     */
    if (footer->magic != FW_MAGIC) {
        return FW_ERR_MAGIC;
    }

    LOG_TEXT("BL: fw ver ");
    LOG_TEXT_N(footer->version, sizeof footer->version);
    LOG_TEXT("\r\n");

    const uint32_t *isr_vector   = (const uint32_t *)FW_BASE;
    const fw_status_t ivt_status = fw_validate_ivt(
        isr_vector, (uint32_t)(uintptr_t)FW_BASE, footer->image_size);

    if (ivt_status != FW_OK) {
        return ivt_status;
    }

    const uint32_t initial_msp   = isr_vector[0];
    const uint32_t reset_handler = isr_vector[1];

    /* Compute CRC-32 over the firmware image payload (vector table + code). */
    const uint8_t *payload  = (const uint8_t *)FW_BASE;
    const uint32_t computed = crc_calculate(payload, footer->image_size);

    /*
     * Validate CRC. A mismatch means the image has been corrupted
     * or was not linked correctly.
     */
    if (computed != footer->image_crc) {
        return FW_ERR_CRC;
    }

    /* Publish the handoff only after every validation step succeeds. */
    handoff->initial_msp   = initial_msp;
    handoff->reset_handler = reset_handler;
    return FW_OK;
}
