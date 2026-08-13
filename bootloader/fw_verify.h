#ifndef FW_VERIFY_H
#define FW_VERIFY_H

#include <stdint.h>

#include "fw_footer.h"
#include "startup.h"

/* The footer describes payload bytes only; the vector table must be followed
   by at least one 16-bit Thumb instruction. */
#define FW_VECTOR_TABLE_SIZE STM32C011_VECTOR_TABLE_SIZE
#define FW_MIN_IMAGE_SIZE    (FW_VECTOR_TABLE_SIZE + 2U)
#define FW_IMAGE_MAX         (FW_SIZE - FW_FOOTER_SIZE)
/* MSP must leave room for at least one stacked exception frame above the
   crash-dump region (first push must not overwrite the dump). */
#define FW_MIN_STACK_BYTES   32U

typedef struct {
    uint32_t initial_msp;
    uint32_t reset_handler;
} fw_handoff_t;

typedef enum {
    FW_OK = 0,
    FW_ERR_MAGIC,
    FW_ERR_VERSION,
    FW_ERR_SIZE,
    FW_ERR_IVT,
    FW_ERR_CRC,
    FW_ERR_ARG
} fw_status_t;

/*
 * Validate a vector table without touching hardware registers. The image
 * base is supplied explicitly so this function can be host-tested.
 */
fw_status_t fw_validate_ivt(const uint32_t *isr_vector,
                            uint32_t image_base,
                            uint32_t image_size);

/*
 * Firmware image verification.
 *
 * Returns FW_OK on success and fills the handoff record consumed by
 * fw_jump(). Otherwise returns a fw_status_t error code.
 */
fw_status_t fw_verify(fw_handoff_t *handoff);

#endif
