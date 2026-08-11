# Host-side tooling

Python tooling for the STM32 bare-metal bootloader (uv-managed). Run via
`uv run --frozen` from the repository root.

| Script             | Purpose |
| ------------------ | ------- |
| `append_footer.py` | Pad firmware to the footer slot, compute CRC, append `fw_footer_t` |
| `crc.py`           | CRC-32/MPEG2 reference (matches STM32 hardware CRC and `crc_reference.c`) |
| `footer.py`        | Footer pack/unpack helpers |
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

## CRC parameters

Polynomial `0x04C11DB7`, init `0xFFFFFFFF`, 32-bit little-endian words MSB-first,
no bit reversal, no final XOR (CRC-32/MPEG2 as used by the STM32C0 CRC unit with defaults).

## Packaging

```bash
uv run --frozen append-footer <input.bin> <output.bin> [--version MAJOR.MINOR.PATCH]
```

### Footer version policy

`append-footer` stores an ASCII SemVer in the footer's 8-byte `version` field.
The bootloader currently accepts any version via
`FW_VERSION_ACCEPT(v) (1)` in [bootloader/fw_footer.h](../bootloader/fw_footer.h)
(placeholder until a minimum/exact policy is chosen).
