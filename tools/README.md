# Host-side tooling

Python tooling for the STM32 bare-metal bootloader (uv-managed). Run via
`uv run --frozen` from the repository root.

| Script             | Purpose |
| ------------------ | ------- |
| `append_footer.py` | Pad firmware to the footer slot, compute CRC, append `fw_footer_t` |
| `fw_update.py`     | Send a packaged image to the bootloader over USART1 (PA0/PA1) |
| `crc.py`           | CRC-32/MPEG2 reference (matches STM32 hardware CRC and `crc_reference.c`) |
| `footer.py`        | Footer pack/unpack helpers |
| `iap.py`           | UART IAP helper |
| `layout.py`        | Flash/RAM layout constants for tests and packaging |

## Layout names

[layout.py](layout.py) mirrors [common/layout.h](../common/layout.h). Names
are same as C (`SRAM_*`, `CRASH_DUMP_*`, `FW_FOOTER_SIZE`, ...).

## Contracts (automated)

- **Layout:** [common/layout.h](../common/layout.h) must match [layout.py](layout.py).
  Enforced by `tests/integration/test_layout_contract.py` and artifact hex/map tests.
- **Footer size:** `_Static_assert(sizeof(fw_footer_t) == 64)` in C and
  `footer.pack_footer()` in Python.
- **CRC:** Known-answer pairs in [tests/helpers/crc_known_answers.py](../tests/helpers/crc_known_answers.py)
  (and the matching `.h`) are checked against `crc.py` (pytest) and
  `tests/unit/helpers/crc_reference.c` (host unit test).
  On-target hardware CRC is not exercised automatically.
- **IAP constants:** [bootloader/fw_iap.h](../bootloader/fw_iap.h) `IAP_ACK` /
  `IAP_NAK` / `IAP_VERSION_LEN` must match [iap.py](iap.py).
  Enforced by `tests/integration/test_iap.py`.

## CRC parameters

Polynomial `0x04C11DB7`, init `0xFFFFFFFF`, 32-bit little-endian words MSB-first,
no bit reversal, no final XOR (CRC-32/MPEG2 as used by the STM32C0 CRC unit with defaults).

## Packaging

```bash
uv run --frozen append-footer <input.bin> <output.bin> [--version MAJOR.MINOR.PATCH]
```

### Footer version policy

`append-footer` stores an ASCII SemVer in the footer's 8-byte `version` field
(NUL-padded).

The incoming major must be **>=** the installed major; otherwise the bootloader
NAKs `FW_ERR_VERSION` **without erasing**. A corrupt or missing installed image
skips the check, so recovery is never blocked. An unparsable incoming major is
always rejected.

## UART update (IAP)

Opt-in: configure the bootloader with `-DBOOTLOADER_IAP_ENABLE=ON` (off in the
default presets). USART1 on PA0 (TX) / PA1 (RX), 115200 8N1, same BRR as the
diag log. Design notes: [docs/iap.md](../docs/iap.md).

1. Package the image.
2. Run the updater, then reset the MCU (or reset first if the current image
   is invalid - the bootloader then waits forever):

```bash
uv run --frozen fw-update --port /dev/cu.usbserial-XXXX build/debug/tests/stub_fw/stub_fw_packaged.bin
```

Protocol: host sends little-endian `FW_MAGIC` (`C011`) plus the 8-byte footer
version. If the version gate passes (see above), the bootloader erases the
firmware slot (not the 4 KB bootloader), ACKs `K`, receives `FW_SIZE` bytes,
programs 64-bit flash words, then verifies the slot once and ACKs `K` before
jumping. Failure is `N` plus a `fw_status_t` byte. A valid image is only
catchable during a 200 ms listen window after reset.

NOTE:
The firmware slot is erased **before** the host is ACKed. A reset or power loss
during the transfer leaves no bootable application; recovery is the bootloader's 
forever-listen loop. There is no second slot and the image does not fit in SRAM.
