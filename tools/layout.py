"""
Memory layout for the selected device pack's bootloader/firmware partition.

Python mirror of device/stm32c011xx/layout.h. Names match the C macros;
values are checked by tests/integration/test_layout_contract.py.
"""


FLASH_SIZE = 32 * 1024
SRAM_SIZE = 6 * 1024

FLASH_BASE = 0x08000000
SRAM_BASE = 0x20000000

FLASH_PAGE_SIZE = 2048
FLASH_PROGRAM_SIZE = 8

BL_BASE = FLASH_BASE
BL_SIZE = 4 * 1024

FW_BASE = FLASH_BASE + BL_SIZE
FW_SIZE = FLASH_SIZE - BL_SIZE

FW_FOOTER_SIZE = 64
FW_FOOTER = FW_BASE + FW_SIZE - FW_FOOTER_SIZE
FW_MAGIC = 0x31313043  # ASCII "C011" little-endian
# Usable image bytes before the footer (matches FW_IMAGE_MAX in fw_verify.h).
FW_IMAGE_MAX = FW_SIZE - FW_FOOTER_SIZE
# Matches FW_MIN_STACK_BYTES in bootloader/fw_verify.h.
FW_MIN_STACK_BYTES = 32

CRASH_DUMP_BASE = SRAM_BASE
CRASH_DUMP_SIZE = 128
CRASH_DUMP_END = CRASH_DUMP_BASE + CRASH_DUMP_SIZE
CRASH_DUMP_RAM_END = SRAM_BASE + SRAM_SIZE
