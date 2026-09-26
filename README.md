# barestm

Bare-metal startup, low-layer drivers, and an optional bootloader for STM32
(no libc). Pull this tree into another firmware project with a git submodule
or CMake FetchContent.

**Supported device today:** STM32C011F6 (Cortex-M0+, 32 KB flash, 6 KB SRAM).
The CMake package is device-selected (`STM32_DEVICE`); adding another STM32
part is a new directory under `device/`. See [docs/porting.md](docs/porting.md).

## Hardware reference

[STM32C011F6 hardware documentation](docs/reference/README.md) provides searchable
register summaries, complete bit layouts, value encodings and usage notes for the
device and Cortex-M0+ core.

## Product modes

| Mode | Link | Flash |
| ---- | ---- | ----- |
| Direct reset | `barestm::firmware_direct` | Full flash @ `0x08000000`, no bootloader |
| Bootloader handoff | `barestm::firmware` (+ opt-in bootloader) | 4 KB bootloader @ `0x08000000`, firmware @ `0x08001000` with a CRC footer |
| Custom layout | `barestm::startup` | Your `MEMORY` map; must `INCLUDE sections.ld` and `INCLUDE ivt.ld` |

Opt-in: `barestm::malloc`, `barestm::rtos_preempt`, `barestm::drivers`.
Do not link malloc and the RTOS in the same image. RTOS details:
[docs/rtos.md](docs/rtos.md).

How to wire this from another repo: [docs/consume.md](docs/consume.md).
Memory map, reset/handoff, and layers: [docs/architecture.md](docs/architecture.md).
In-tree examples: [example/README.md](example/README.md).

Minimal handoff consumer:

```cmake
set(BARESTM_BUILD_BOOTLOADER ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(barestm)

add_executable(app src/main.c)
target_link_libraries(app PRIVATE barestm::firmware)
barestm_target_image(app FOOTER)
```

Set the ARM toolchain **before** `project()` - [docs/consume.md](docs/consume.md)
explains submodule vs FetchContent.

## This repo as CMake root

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

### Format

[`.clang-format`](.clang-format) matches the usual tree style (Allman functions,
K&R control flow, `type *name`, ~80 columns). clangd and the Clang-Format
extension pick it up automatically.

```bash
clang-format -i path/to/file.c
find bootloader core device drivers example rtos tests \( -name '*.c' -o -name '*.h' \) \
  | xargs clang-format -i
```

### Flash (J-Link)

Requires `JLinkExe` on `PATH`. Without it, the `flash_*` / `erase` targets
are not created.

```bash
cmake --build --preset arm-gcc-debug --target flash_all
```

Flashes `bootloader_packaged.bin` @ `0x08000000` and `stub_fw_packaged.bin` @
`0x08001000`. Consumers: `barestm_jlink_load(<target> <address> [PACKAGED])`.

### UART firmware update (opt-in)

Off by default. Enable `BL_IAP_ENABLE` (preset `arm-gcc-release-iap`,
or `-DBL_IAP_ENABLE=ON` on any ARM preset). USART1 PA0/PA1 at
115200 8N1 listens briefly after reset (and forever if the image is invalid,
or if firmware wrote `IAP_REQUEST_MAGIC` via `crash_dump_request_iap()`).
Incoming major must be >= a still-valid installed major. Protocol, version
gate, and recovery: [docs/iap.md](docs/iap.md).

```bash
cmake --preset arm-gcc-release-iap && cmake --build --preset arm-gcc-release-iap
uv run --frozen fw-update --port /dev/cu.usbserial-XXXX \
    build/release-iap/tests/stub_fw/stub_fw_packaged.bin
```

Reset the MCU while the tool waits for `K`. Details: [tools/README.md](tools/README.md).

### Optional diagnostics

```bash
cmake --preset arm-gcc-debug-diag && cmake --build --preset arm-gcc-debug-diag
```

- `CRASH_DUMP_UART_ENABLE` - labeled hex crash dump on USART1 (PA0 TX).
- `BL_DEBUG_LOG` - `none|usart|rtt`; short `BL: ...` strings over
  USART1 (`usart`) or SEGGER RTT channel 0 (`rtt`, fetched from SEGGER's
  official GitHub at configure time).

RTT log presets (see [docs/consume.md](docs/consume.md)):

```bash
cmake --preset arm-gcc-debug-diag-rtt && cmake --build --preset arm-gcc-debug-diag-rtt
cmake --build --preset arm-gcc-debug-diag-rtt --target rtt
```

The `rtt` target runs JLinkRTTLogger and writes RTT channel 0 to
`build/debug-diag-rtt/rtt.log` (Ctrl-C to stop).

Flash/SRAM of the bootloader (plain, debug log, UART update) and the
malloc / RTOS example images: [docs/architecture.md](docs/architecture.md#image-sizes-stm32c011f6).
After a dump the bootloader always clears the SRAM magic (so the next
reset is a fresh boot) and continues to verify/jump. UART is only the
report path; it does not control whether magic is kept.

### Tools

Host Python helpers: [tools/README.md](tools/README.md).
