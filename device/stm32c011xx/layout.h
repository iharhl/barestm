#ifndef LAYOUT_H
#define LAYOUT_H

/*
 * Flash/RAM partition layout for the STM32C011xx device pack
 * (STM32C011F6: 32 KB flash, 6 KB SRAM).
 * Must match tools/layout.py (enforced by tests/integration/test_layout_contract.py).
 */

#define FLASH_BASE         0x08000000U
#define FLASH_SIZE         (32U * 1024U)
/* Silicon flash page size. */
#define FLASH_PAGE_SIZE    2048U
/* Program granule: one 64-bit ECC word. */
#define FLASH_PROGRAM_SIZE 8U

#define SRAM_BASE          0x20000000U
#define SRAM_SIZE          (6U * 1024U)

/* Base address of the bootloader region in flash. */
#define BL_BASE            FLASH_BASE
/* Size of the bootloader region in flash. */
#define BL_SIZE            (4U * 1024U)

/* Base address of the firmware region in flash (after bootloader). */
#define FW_BASE            (FLASH_BASE + BL_SIZE)
/* Size of the firmware region in flash. */
#define FW_SIZE            (FLASH_SIZE - BL_SIZE)

/* Size of the firmware footer in bytes. */
#define FW_FOOTER_SIZE     64U
/* Address of the footer: last FW_FOOTER_SIZE bytes of the firmware region. */
#define FW_FOOTER_BASE     (FW_BASE + FW_SIZE - FW_FOOTER_SIZE)
/* Size of the firmware magic enter code in bytes. */
#define FW_MAGIC_SIZE      4U
/* First firmware-slot flash page. */
#define FW_START_PAGE      (BL_SIZE / FLASH_PAGE_SIZE)
/*
 * Magic number identifying a valid firmware image.
 * Value 0x31313043 = ASCII "C011" as a little-endian 32-bit integer.
 * The bootloader rejects any image whose footer magic does not match.
 */
#define FW_MAGIC           0x31313043U

#define CRASH_DUMP_BASE    SRAM_BASE
#define CRASH_DUMP_SIZE    128U
#define CRASH_DUMP_END     (CRASH_DUMP_BASE + CRASH_DUMP_SIZE)
#define CRASH_DUMP_RAM_END (SRAM_BASE + SRAM_SIZE)

_Static_assert((BL_SIZE % FLASH_PAGE_SIZE) == 0U,
               "FW_START_PAGE must not truncate BL_SIZE");

#endif /* LAYOUT_H */
