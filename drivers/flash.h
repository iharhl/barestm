#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>

#include "layout.h"

#define FLASH_PAGE_COUNT  (FLASH_SIZE / FLASH_PAGE_SIZE)
#define FLASH_ERASED_BYTE 0xFFU

/*
 * Unlock the flash programming interface.
 * Returns 1 on success, 0 if the controller stayed locked.
 */
int flash_unlock(void);

/*
 * Lock the flash programming interface.
 */
void flash_lock(void);

/*
 * Erase one FLASH_PAGE_SIZE flash page. page is a silicon page index
 * (0 .. FLASH_PAGE_COUNT-1).
 * Returns 1 on success.
 */
int flash_erase_page(uint32_t page);

/*
 * Program one FLASH_PROGRAM_SIZE granule at a FLASH_PROGRAM_SIZE-aligned
 * address inside the flash array. buf points to FLASH_PROGRAM_SIZE bytes.
 * Returns 1 on success.
 *
 * Family-driver contract: a device pack with a different program granule
 * implements flash_program() against its own FLASH_PROGRAM_SIZE (C0: 64-bit
 * words, G0/L4: double words, F1: halfwords). The shared bootloader only
 * calls this API, one granule per call.
 */
int flash_program(uint32_t addr, const uint8_t buf[FLASH_PROGRAM_SIZE]);

#endif /* FLASH_H */
