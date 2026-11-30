#ifndef FLASH_H
#define FLASH_H

/**
 * @file
 * @brief Flash programming interface: unlock, page erase and program.
 */

#include <stdbool.h>
#include <stdint.h>

#include "layout.h"

/**
 * @brief Unlock the flash programming interface.
 *
 * @retval true  Unlocked.
 * @retval false The controller stayed locked.
 */
bool flash_unlock(void);

/** @brief Lock the flash programming interface. */
void flash_lock(void);

/**
 * @brief Erase one FLASH_PAGE_SIZE flash page.
 *
 * @param page Silicon page index, 0 .. FLASH_PAGE_COUNT-1.
 *
 * @retval true  Erased.
 * @retval false Failed.
 */
bool flash_erase_page(uint32_t page);

/**
 * @brief Program one FLASH_PROGRAM_SIZE granule inside the flash array.
 *
 * Family-driver contract: a device pack with a different program granule
 * implements flash_program() against its own FLASH_PROGRAM_SIZE (C0: 64-bit
 * words, G0/L4: double words, F1: halfwords). The shared bootloader only
 * calls this API, one granule per call.
 *
 * @param addr FLASH_PROGRAM_SIZE-aligned address.
 * @param buf  FLASH_PROGRAM_SIZE bytes to program.
 *
 * @retval true  Programmed.
 * @retval false Failed.
 */
bool flash_program(uint32_t addr, const uint8_t buf[FLASH_PROGRAM_SIZE]);

#endif /* FLASH_H */
