#ifndef FW_VERIFY_H
#define FW_VERIFY_H

#include <stdint.h>

#include "fw_footer.h"
#include "startup.h"


/* The footer describes payload bytes only; the vector table must be followed
   by at least one 16-bit Thumb instruction. */
#define FW_VECTOR_TABLE_SIZE  STM32C011_VECTOR_TABLE_SIZE
#define FW_MIN_IMAGE_SIZE     (FW_VECTOR_TABLE_SIZE + 2U)
#define FW_IMAGE_MAX          (FW_SIZE - FW_FOOTER_SIZE)

typedef struct {
    uint32_t initial_msp;
    uint32_t reset_handler;
} fw_handoff_t;

/*
 * Validate a vector table without touching hardware registers. The image
 * base is supplied explicitly so this function can be host-tested.
 */
int fw_validate_vector_table(const uint32_t *vectors,
                             uint32_t image_base,
                             uint32_t image_size);

/*
 * Firmware image verification.
 *
 * Returns 1 (valid) or 0 (invalid / not present).
 * On success fills the handoff record consumed by fw_jump().
 */
int fw_verify(fw_handoff_t *handoff);

#endif
