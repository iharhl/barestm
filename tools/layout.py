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
FLASH_ERASED_BYTE = 0xFF

BL_BASE = FLASH_BASE
BL_SIZE = 4 * 1024

FW_BASE = FLASH_BASE + BL_SIZE
FW_SIZE = FLASH_SIZE - BL_SIZE

FW_FOOTER_SIZE = 64
FW_FOOTER_BASE = FW_BASE + FW_SIZE - FW_FOOTER_SIZE
FW_MAGIC = 0x31313043  # ASCII "C011" little-endian
FW_MAGIC_SIZE = 4
FW_START_PAGE = BL_SIZE // FLASH_PAGE_SIZE
# Usable image bytes before the footer (matches FW_IMAGE_MAX_SIZE in fw_verify.h).
FW_IMAGE_MAX_SIZE = FW_SIZE - FW_FOOTER_SIZE
# Matches FW_MIN_STACK_SIZE in bootloader/fw_verify.h.
FW_MIN_STACK_SIZE = 32
# Matches FW_IMAGE_MIN_SIZE derivation (vector table + 1 Thumb instr).
FW_IMAGE_MIN_SIZE = (16 + 32) * 4 + 2

CRASH_DUMP_BASE = SRAM_BASE
CRASH_DUMP_SIZE = 128
CRASH_DUMP_END = CRASH_DUMP_BASE + CRASH_DUMP_SIZE
CRASH_DUMP_RAM_END = SRAM_BASE + SRAM_SIZE
