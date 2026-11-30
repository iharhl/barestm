#ifndef LAYOUT_H
#define LAYOUT_H

/**
 * @file
 * @brief Flash/RAM partition layout for the STM32C011xx device pack
 * (32 KB flash, 6 KB SRAM).
 *
 * Must match tools/layout.py (enforced by
 * tests/integration/test_layout_contract.py).
 */

#define FLASH_BASE         0x08000000U
#define FLASH_SIZE         (32U * 1024U)
#define FLASH_PAGE_SIZE    2048U
#define FLASH_PAGE_COUNT   (FLASH_SIZE / FLASH_PAGE_SIZE)
/** @brief Program granule: one 64-bit ECC word. */
#define FLASH_PROGRAM_SIZE 8U
/** @brief Value of every byte after an erase. */
#define FLASH_ERASED_BYTE  0xFFU

#define SRAM_BASE          0x20000000U
#define SRAM_SIZE          (6U * 1024U)
#define SRAM_END           (SRAM_BASE + SRAM_SIZE)

/** @brief Base address of the bootloader region in flash. */
#define BL_BASE            FLASH_BASE
/** @brief Size of the bootloader region in flash. */
#define BL_SIZE            (4U * 1024U)

/** @brief Base address of the firmware region in flash (after bootloader). */
#define FW_BASE            (FLASH_BASE + BL_SIZE)
/** @brief Size of the firmware region in flash. */
#define FW_SIZE            (FLASH_SIZE - BL_SIZE)

/** @brief Size of the firmware footer in bytes. */
#define FW_FOOTER_SIZE     64U
/**
 * @brief Address of the footer: last FW_FOOTER_SIZE bytes of the firmware
 * region.
 */
#define FW_FOOTER_BASE     (FW_BASE + FW_SIZE - FW_FOOTER_SIZE)
/** @brief Size of the firmware magic enter code in bytes. */
#define FW_MAGIC_SIZE      4U
/** @brief First firmware-slot flash page. */
#define FW_START_PAGE      (BL_SIZE / FLASH_PAGE_SIZE)
/**
 * @brief Magic number identifying a valid firmware image.
 *
 * Value 0x31313043 = ASCII "C011" as a little-endian 32-bit integer.
 * The bootloader rejects any image whose footer magic does not match.
 */
#define FW_MAGIC           0x31313043U

/**
 * @name Retained boot-data region at the SRAM base that survives resets
 * @{
 */
#define BOOTDATA_BASE      SRAM_BASE
#define BOOTDATA_SIZE      128U
#define BOOTDATA_END       (BOOTDATA_BASE + BOOTDATA_SIZE)
/** @} */

/* C only: exc_entry.S also includes this file. */
#ifndef __ASSEMBLER__
_Static_assert((BL_SIZE % FLASH_PAGE_SIZE) == 0U,
               "FW_START_PAGE must not truncate BL_SIZE");
#endif

#endif /* LAYOUT_H */
