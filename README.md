# stm32-baremetal

Lightweight STM32C011F6 bootloader, shared startup, and low-layer drivers (no libc).

## Memory layout

```
Flash (32 KB):
  0x08000000  +-------------------------+
              | Bootloader (4 KB)       |
  0x08000FFF  |                         |
  0x08001000  +-------------------------+
              | Firmware vector table   |  <- FW_BASE (SCB_VTOR)
              | & code (.text, .rodata) |
              | & padding (0xFF)        |
  0x08007FBF  | (up to 28 KB - 64 B)    |
  0x08007FC0  +-------------------------+
              | fw_footer_t (64 B)      |  <- FW_FOOTER
  0x08007FFF  +-------------------------+

SRAM (6 KB):
  0x20000000  +-----------------------+
              | crash_dump_t (64 B)   |  never re-initialised by CRT
  0x20000040  +-----------------------+
              | .data / .bss / .noinit|
              | heap (if malloc) /    |
              | stack                 |
  0x20001800  +-----------------------+
```

Every MEMORY map that defines RAM starts at `0x20000040` so `.data`/`.bss`
never touch the dump. Allocator notes: [docs/malloc.md](docs/malloc.md).

## Build & test

Requires `arm-none-eabi-gcc`, CMake 3.20+, Ninja, and
[uv](https://docs.astral.sh/uv/) (integration tests + firmware packaging).

```bash
uv sync
cmake --preset arm-gcc-debug && cmake --build --preset arm-gcc-debug
ctest --preset arm-gcc-debug --output-on-failure
```

Host unit tests: `cmake --preset host-tests && cmake --build --preset host-tests`
then `ctest --preset host-tests --output-on-failure`.

Presets, workflows, flash/erase targets, and VS Code / CMake Tools usage:
[docs/vscode.md](docs/vscode.md).

## Format

[`.clang-format`](.clang-format) matches the usual tree style (Allman functions,
K&R control flow, `type *name`, ~80 columns). clangd and the Clang-Format
extension pick it up automatically.

```bash
clang-format -i path/to/file.c
find bootloader common drivers example tests \( -name '*.c' -o -name '*.h' \) \
  | xargs clang-format -i
```

Formatting may still nudge some alignment or wrapping; the config covers the
common case, not every hand-tuned line.

## Flash (J-Link)

```bash
cmake --build --preset arm-gcc-debug --target flash_all
```

Flashes `bootloader.bin` @ `0x08000000` and `stub_fw_packaged.bin` @ `0x08001000`.

## UART firmware update (opt-in)

Off by default. Enable `BOOTLOADER_IAP_ENABLE`, then USART1 PA0/PA1 at 115200 8N1
listens briefly after reset (and forever if the image is invalid). Incoming
major must be >= a still-valid installed major; recovery skips that check.
See [docs/iap.md](docs/iap.md).

```bash
cmake --preset arm-gcc-debug -DBOOTLOADER_IAP_ENABLE=ON
cmake --build --preset arm-gcc-debug
uv run --frozen fw-update --port /dev/cu.usbserial-XXXX \
    build/debug/tests/stub_fw/stub_fw_packaged.bin
```

Reset the MCU while the tool waits for `K`. Details: [tools/README.md](tools/README.md).

## Optional diagnostics

```bash
cmake --preset arm-gcc-debug-diag && cmake --build --preset arm-gcc-debug-diag
```

- `CRASH_DUMP_UART_ENABLE` - labeled hex crash dump on USART1 (PA0 TX).
- `BOOTLOADER_DEBUG_LOG_ENABLE` - short `BL: …` strings on USART1.
- `BOOTLOADER_IAP_ENABLE` - UART firmware update (`fw-update`).

With both on, the debug bootloader is ~2 KB / 4 KB flash (`build/debug-diag`);
release with diagnostics ~2.1 KB. UART success clears dump magic (fresh boot
next reset); without UART, magic persists for J-Link inspect.

## Tools

Host Python helpers: [tools/README.md](tools/README.md).


## TODO

1. When CI is added: run `clang-format --dry-run --Werror` on PR builds and
   fail if any `.c`/`.h` file would change.
