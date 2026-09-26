#ifndef FW_VERIFY_H
#define FW_VERIFY_H

#include <stdint.h>

#include "fw_footer.h"
#include "startup.h"

/* A Thumb handler must have a complete 16-bit instruction in the image. */
#define FW_MIN_INSTR_SIZE   2U
/* Stack must stay 8-byte aligned (AArch32 AAPCS). */
#define FW_STACK_ALIGN_MASK 0x07U
/* MSP + reset vector at the image start. */
#define FW_IVT_HEADER_WORDS 2U
/* The footer describes payload bytes only; the vector table must be followed
   by at least one 16-bit Thumb instruction. */
#define FW_IMAGE_MIN_SIZE   (STM32_VECTOR_TABLE_SIZE + FW_MIN_INSTR_SIZE)
#define FW_IMAGE_MAX_SIZE   (FW_SIZE - FW_FOOTER_SIZE)
/* MSP must leave room for at least one stacked exception frame above the
   crash-dump region (first push must not overwrite the dump). */
#define FW_MIN_STACK_SIZE   32U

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
    FW_ERR_ARG_NULL,
    FW_ERR_FLASH,
    FW_ERR_TIMEOUT
} fw_status_t;

/*
 * Firmware image verification.
 *
 * Returns FW_OK on success and fills the handoff record consumed by
 * fw_jump(). Otherwise returns a fw_status_t error code.
 */
fw_status_t fw_verify(fw_handoff_t *handoff);

#endif /* FW_VERIFY_H */
