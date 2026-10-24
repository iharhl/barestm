#ifndef FW_IMAGE_H
#define FW_IMAGE_H

#include <stddef.h>
#include <stdint.h>

#include "fw_footer.h"

/*
 * Host-only helpers to assemble a firmware slot in RAM.
 */

/* Footer version for images whose version does not matter to the test. */
#define FW_IMAGE_TEST_VERSION "0.0.1"

void fw_image_encode_version(char *out, const char *version);

fw_footer_t *fw_image_footer(uint8_t *slot);

void fw_image_write_footer(uint8_t *slot,
                           uint32_t magic,
                           uint32_t size,
                           uint32_t crc,
                           const char *version);

void fw_image_install_valid(uint8_t *slot, size_t payload, const char *version);

void fw_image_install_valid_at(uint8_t *slot,
                               size_t payload,
                               const char *version,
                               uintptr_t image_base);

/* Overwrite one vector-table word and refresh the footer CRC. */
void fw_image_set_vector(uint8_t *slot, unsigned index, uint32_t value);

#endif /* FW_IMAGE_H */
