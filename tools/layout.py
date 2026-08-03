"""
Memory layout for the STM32C011F6 bootloader/firmware partition.

Single Python source of truth for the flash/RAM layout. It mirrors the
C sources and linker scripts and MUST match them (see tools/README.md).
"""


FLASH_SIZE = 32 * 1024
RAM_SIZE = 6 * 1024

FLASH_BASE = 0x08000000
RAM_BASE = 0x20000000

BL_BASE = FLASH_BASE
BL_SIZE = 4 * 1024

FW_BASE = 0x08001000
FW_SIZE = FLASH_SIZE - BL_SIZE


FOOTER_SIZE = 64
FOOTER_OFFSET = FW_SIZE - FOOTER_SIZE
FW_FOOTER = FW_BASE + FW_SIZE - FOOTER_SIZE

DUMP_BASE = RAM_BASE
DUMP_SIZE = 64