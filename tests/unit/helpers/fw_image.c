#include "fw_image.h"

#include <string.h>

#include "crc_reference.h"
#include "flash.h"
#include "fw_verify.h"

void fw_image_encode_version(char *out, const char *version)
{
    const size_t n = sizeof(((fw_footer_t *)0)->version);

    memset(out, 0, n);
    for (size_t i = 0; version[i] != '\0' && i < n; i++) {
        out[i] = version[i];
    }
}

fw_footer_t *fw_image_footer(uint8_t *slot)
{
    return (fw_footer_t *)(void *)(slot + FW_SIZE - FW_FOOTER_SIZE);
}

void fw_image_write_footer(uint8_t *slot,
                           uint32_t magic,
                           uint32_t size,
                           uint32_t crc,
                           const char *version)
{
    fw_footer_t *footer = fw_image_footer(slot);

    memset(footer, 0, sizeof(*footer));
    footer->magic      = magic;
    footer->image_size = size;
    footer->image_crc  = crc;
    fw_image_encode_version(footer->version, version);
}

void fw_image_install_valid(uint8_t *slot, size_t payload, const char *version)
{
    fw_image_install_valid_at(slot, payload, version, (uintptr_t)slot);
}

void fw_image_install_valid_at(uint8_t *slot,
                               size_t payload,
                               const char *version,
                               uintptr_t image_base)
{
    memset(slot, FLASH_ERASED_BYTE, FW_SIZE);
    for (size_t i = 0; i < payload; i++) {
        slot[i] = (uint8_t)(i * 7u + 3u);
    }

    memset(slot, 0, STM32_VECTOR_TABLE_SIZE);
    *(uint32_t *)(void *)(slot + 0) = SRAM_BASE + SRAM_SIZE;
    *(uint32_t *)(void *)(slot + 4) =
        (uint32_t)(image_base + STM32_VECTOR_TABLE_SIZE) | 1u;

    fw_image_write_footer(slot, FW_MAGIC, (uint32_t)payload,
                          crc_reference_stm32(slot, payload), version);
}

void fw_image_set_vector(uint8_t *slot, unsigned index, uint32_t value)
{
    fw_footer_t *footer = fw_image_footer(slot);

    *(uint32_t *)(void *)(slot + 4U * (size_t)index) = value;
    footer->image_crc = crc_reference_stm32(slot, footer->image_size);
}
