/*
 * Example: firmware without bootloader but with opt-in allocator.
 *
 * Links barestm::firmware_direct + barestm::malloc.
 * Demonstrates malloc, calloc, realloc, and free.
 */

#include "malloc.h"
#include "system.h"

/* Each error owns one bit. */
#define ALLOC_MALLOC_FAIL  (1U << 0)
#define ALLOC_CALLOC_FAIL  (1U << 1)
#define ALLOC_REALLOC_FAIL (1U << 2)
#define ALLOC_ZERO_FAIL    (1U << 3)
#define ALLOC_COPY_FAIL    (1U << 4)

/* Keep results available to the debugger after main finishes its work. */
static volatile uint32_t observed          = UINT32_MAX;
static volatile uint32_t allocation_status = UINT32_MAX;

int main(void)
{
    uint32_t status = 0U;

    /* malloc reserves 16 bytes with unspecified contents. calloc reserves
       1 * 32 bytes and must initialize every byte to zero. */
    uint8_t *p = malloc(16);
    uint8_t *z = calloc(1, 32);

    if (p == 0) {
        status |= ALLOC_MALLOC_FAIL;
    } else {
        for (uint32_t i = 0U; i < 16U; i++) {
            p[i] = (uint8_t)(0xA0U + i);
        }
    }
    if (z != 0) {
        /* Read the allocation as individual bytes. */
        uint32_t nonzero = 0U;
        for (uint32_t i = 0U; i < 32U; i++) {
            nonzero |= z[i];
        }
        observed = nonzero;
        if (nonzero != 0U) {
            status |= ALLOC_ZERO_FAIL;
        }
    } else {
        status |= ALLOC_CALLOC_FAIL;
    }

    /* Grow to 64 bytes; realloc may move the allocation to a new address.
       Keep p until we know it succeeded: on failure, realloc returns null
       but the original allocation still belongs to us and must be freed.
       If the first malloc failed, realloc(NULL, 64) acts like malloc(64). */
    uint8_t *grown = realloc(p, 64);
    if (grown != 0) {
        /* On success, use only the returned pointer; the old one is invalid. */
        p = grown;
        if ((status & ALLOC_MALLOC_FAIL) == 0U) {
            /* realloc must preserve the original 16 payload bytes. */
            for (uint32_t i = 0U; i < 16U; i++) {
                if (p[i] != (uint8_t)(0xA0U + i)) {
                    status |= ALLOC_COPY_FAIL;
                }
            }
        }
    } else {
        status |= ALLOC_REALLOC_FAIL;
    }
    /* Release the resized block, or the original block if resizing failed.
       free(NULL) is harmless, so these calls also handle allocation failures. */
    free(p);
    free(z);

    /* Publish a result only after both frees return. */
    allocation_status = status;
    system_halt();
}
