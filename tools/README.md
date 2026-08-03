# Host-side tooling

Python tooling for the STM32 bare-metal bootloader (uv-managed). Runs via
`uv run` from the repository root.

| Script                  | Purpose                                          |
| ----------------------- | ------------------------------------------------ |
| `append_footer.py`      | Pad a firmware binary with 0xFF and append the footer with CRC and metadata |
| `crc.py`                | CRC-32/MPEG2 implementation matching the STM32 hardware CRC unit |
| `pad_bin.py`            | Pad a raw binary to a fixed partition size with 0xFF (bootloader image) |
| `footer.py`             | Footer constants (MAGIC/VERSION) and pack/unpack |
| `layout.py`             | **Single Python source of truth** for the memory layout |

## Known duplication: memory layout constants

The memory layout is defined once on the Python side in `tools/layout.py`,
but the same values are re-stated in several other places. These locations MUST be kept in sync:

| Constant                      | Value         |  Duplicated in                                                           |
| ----------------------------- | --------------| ------------------------------------------------------------------------ |
| `BL_BASE` & `FLASH_BASE`      | `0x08000000`  | `common/stm32c011xx.h` (`FLASH_BASE`), `bootloader/linker.ld`            | 
| `BL_SIZE`                     | `4K`          | `bootloader/linker.ld` (`LENGTH = 4K`)                                   |
| `FW_BASE`                     | `0x08001000`  | `bootloader/fw_footer.h` (`FW_BASE`), `tests/stub_fw/linker.ld`          |
| `FW_SIZE`                     | `28K`         | `bootloader/fw_footer.h` (`FW_SIZE` = `32K - 4K`)                        |
| `FW_FOOTER`                   | `0x08007FC0`  | `bootloader/fw_footer.h` (`FW_FOOTER`)                                   |
| `RAM_BASE`                    | `0x20000000`  | `common/stm32c011xx.h` (`SRAM_BASE`), `common/crash_dump.h` (`CRASH_DUMP_BASE`); linker scripts use `RAM ORIGIN = RAM_BASE + DUMP_SIZE` |
| `RAM_SIZE`                    | `6K`          | `common/stm32c011xx.h` (`SRAM_SIZE`); linker scripts use `RAM LENGTH = RAM_SIZE - DUMP_SIZE` |
| `DUMP_BASE`                   | `0x20000000`  | `common/crash_dump.h` (`CRASH_DUMP_BASE`)                                |
| `DUMP_SIZE`                   | `64`          | `common/crash_dump.h` (`CRASH_DUMP_SIZE`), both linker scripts (`RAM ORIGIN`/`LENGTH` offsets), `cmake/size_report.sh` (`DUMP_RESERVE`) |
| `FOOTER_SIZE`                 | `64`          | `bootloader/fw_footer.h` (`FW_FOOTER_SIZE`), `tests/stub_fw/linker.ld`   |
| `FOOTER_OFFSET`               | `28K - 64`    | `bootloader/fw_verify.c` (`FW_IMAGE_MAX` = `FW_SIZE - FW_FOOTER_SIZE`)   |
| `MAGIC`                       | `0x31313043`  | `bootloader/fw_footer.h` (`FW_MAGIC`)                                    |
| `VERSION`                     | `"1.0.0"`     | `bootloader/fw_footer.h` (`FW_VERSION`)                                  |

Additional mirror copies:

- `bootloader/linker.ld` - flash/RAM `ORIGIN`/`LENGTH`, `FW_BASE`/`FW_SIZE` symbols.
- `tests/stub_fw/linker.ld` - firmware `ORIGIN = 0x08001000`, `LENGTH = 28K - 64`.
- `cmake/size_report.sh` - default limits `4096` / `6144` / `32768`; RAM total is the physical 6 KB and the 64-byte crash-dump is counted as reserved usage (`DUMP_RESERVE`).

There is no automatic cross-check between the Python and C copies; the
integration suite (`tests/integration/test_artifacts.py`) derives all of its
expectations from `tools/layout.py` and `tools/footer.py`, so
`bootloader/fw_footer.h` and the linker scripts must agree with them.

## Known duplication: CRC algorithm

The CRC-32 (CRC-32/MPEG2) algorithm must produce identical results from three
independent implementations:

| Implementation                | Location                                  |
| ----------------------------- | ----------------------------------------- |
| Python reference              | `tools/crc.py`                            |
| Host C reference (unit tests) | `tests/unit/helpers/crc_reference.c`      |
| Hardware CRC peripheral       | `drivers/crc.c`                           |

Algorithm: polynomial `0x04C11DB7`, init `0xFFFFFFFF`, processed
32-bit-word-wise (4 bytes grouped little-endian, MSB fed first), no bit
reversal, no final XOR.