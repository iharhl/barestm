#ifndef FLASH_H
#define FLASH_H

#include <stdint.h>

#include "stm32c011xx.h"

#define FLASH_PAGE_SIZE  2048U
#define FLASH_PAGE_COUNT (FLASH_SIZE / FLASH_PAGE_SIZE)
/* Page no. where the firmware slot begins. */
#define FLASH_FW_PAGE0   (BL_SIZE / FLASH_PAGE_SIZE)

_Static_assert((FW_SIZE % 8U) == 0U,
               "IAP programs the firmware slot in 64-bit words");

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
 * Erase every page of the firmware slot.
 * Returns 1 on success.
 */
int flash_erase_firmware(void);

/*
 * Program one 64-bit flash word at an 8-byte-aligned address inside the
 * firmware slot. Returns 1 on success.
 */
int flash_program_dword(uint32_t addr, uint32_t lo, uint32_t hi);

#endif /* FLASH_H */
