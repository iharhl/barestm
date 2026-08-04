#include "stm32c011xx.h"
#include "crash_dump.h"
#include "crc.h"
#include "fw_verify.h"

static int fw_handler_address_valid(uint32_t handler,
                                    uint32_t code_base,
                                    uint32_t image_end)
{
    /* The handler must be Thumb code (bit 0 set). */
    if ((handler & 0x01U) == 0U) {
        return 0;
    }

    /* The handler's target must lie inside the firmware image. */
    const uint32_t target = handler & ~0x01U;
    if (target < code_base || target >= image_end) {
        return 0;
    }

    /* A Thumb handler must have a complete 16-bit instruction in the image. */
    return image_end - target >= 2U;
}

int fw_validate_vector_table(const uint32_t *vectors,
                             uint32_t image_base,
                             uint32_t image_size)
{
    if (vectors == 0) {
        return 0;
    }

    /* Reject if size is out of bounds. */
    if (image_size < FW_MIN_IMAGE_SIZE || image_size > FW_IMAGE_MAX) {
        return 0;
    }

    const uint32_t msp = vectors[0];
    const uint32_t reset = vectors[1];

    /* The application stack starts after the reserved crash-dump region. */
    if (msp < CRASH_DUMP_END ||
        msp > SRAM_BASE + SRAM_SIZE ||
        (msp & 0x07U) != 0U) {
        return 0;
    }

    const uint32_t image_end = image_base + image_size;
    const uint32_t code_base = image_base + FW_VECTOR_TABLE_SIZE;

    /* The reset vector must enter Thumb code after the complete vector table. */
    if (!fw_handler_address_valid(reset, code_base, image_end)) {
        return 0;
    }

    /* Every populated exception/IRQ vector must point into this image. */
    for (uint32_t i = 2U; i < STM32C011_VECTOR_COUNT; i++) {
        if (vectors[i] != 0U &&
            !fw_handler_address_valid(vectors[i], code_base, image_end)) {
            return 0;
        }
    }

    return 1;
}

int fw_verify(fw_handoff_t *handoff)
{
    if (handoff == 0) {
        return 0;
    }
    handoff->initial_msp = 0U;
    handoff->reset_handler = 0U;

    /* Read the firmware footer from flash. */
    const fw_footer_t *footer = (const fw_footer_t *)FW_FOOTER;

    /* Reject if magic number is missing (no image present or
       flash is erased). */
    if (footer->magic != FW_MAGIC) {
        return 0;
    }

    /* Reject if the footer version is not one the bootloader accepts.
       Placeholder policy: currently accepts every version. */
    if (!FW_VERSION_ACCEPT(footer->version)) {
        return 0;
    }

    const uint32_t *vectors = (const uint32_t *)FW_BASE;

    if (!fw_validate_vector_table(vectors,
                                  (uint32_t)(uintptr_t)FW_BASE,
                                  footer->image_size)) {
        return 0;
    }

    const uint32_t initial_msp = vectors[0];
    const uint32_t reset_handler = vectors[1];

    /* Compute CRC-32 over the firmware image payload (vector table + code). */
    const uint8_t *payload = (const uint8_t *)FW_BASE;
    const uint32_t computed =
        crc_calculate(payload, footer->image_size);

    /* Validate CRC. A mismatch means the image has been corrupted
       or was not linked correctly. */
    if (computed != footer->image_crc) {
        return 0;
    }

    /* Publish the handoff only after every validation step succeeds. */
    handoff->initial_msp = initial_msp;
    handoff->reset_handler = reset_handler;
    return 1;
}
