# Consuming this package

This repo is a **source-tree** CMake package (`FetchContent` or
`add_subdirectory`). There is no `find_package` install. The ARM toolchain
must be set **before** the consumer's `project()`.

Supported device: **STM32C011F6** (`STM32_DEVICE=stm32c011xx`, the default).

## Submodule (recommended)

The package path is known before `project()`, so presets can point at this
repo's toolchain:

```
your-fw/
  external/stm32-baremetal/   # git submodule
  src/main.c
  CMakeLists.txt
  CMakePresets.json
```

`CMakePresets.json`:

```json
{
  "version": 6,
  "configurePresets": [
    {
      "name": "arm-debug",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/build/debug",
      "cacheVariables": {
        "CMAKE_TOOLCHAIN_FILE":
          "${sourceDir}/external/stm32-baremetal/cmake/toolchain.cmake",
        "CMAKE_BUILD_TYPE": "Debug"
      }
    }
  ]
}
```

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_fw C ASM)

add_subdirectory(external/stm32-baremetal)

add_executable(app src/main.c)
target_link_libraries(app PRIVATE stm32::firmware)
stm32_target_image(app FOOTER)
```

Direct-reset (no bootloader):

```cmake
target_link_libraries(app PRIVATE stm32::firmware_direct)
stm32_target_image(app)
```

Custom MEMORY map:

```cmake
target_link_libraries(app PRIVATE stm32::startup)
stm32_target_image(app LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld)
```

The custom script must `INCLUDE sections.ld` (and, for C011, `INCLUDE ivt.ld`).
RAM origin is `0x20000040` so the 64-byte crash dump at SRAM base is never
part of `.data`/`.bss`. See [example/custom_fw/linker.ld](../example/custom_fw/linker.ld).

## FetchContent

`FetchContent_MakeAvailable` usually runs **after** `project()`, so you cannot
discover `cmake/toolchain.cmake` from the fetched tree on the first configure.
Give the consumer its own Generic `arm-none-eabi` toolchain (this repo's
[cmake/toolchain.cmake](../cmake/toolchain.cmake) is MCU-agnostic; `-mcpu`
comes from `stm32::compile_options`), then:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_fw C ASM)

include(FetchContent)
# Set cache options BEFORE MakeAvailable.
set(STM32_DEVICE stm32c011xx CACHE STRING "")
set(STM32_BUILD_BOOTLOADER ON CACHE BOOL "" FORCE)
set(CRASH_DUMP_UART_ENABLE OFF CACHE BOOL "" FORCE)

FetchContent_Declare(stm32-baremetal
    GIT_REPOSITORY https://github.com/iharhl/stm32-ll-bootloader.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(stm32-baremetal)

add_executable(app src/main.c)
target_link_libraries(app PRIVATE stm32::firmware)
stm32_target_image(app FOOTER)
```

Pin `GIT_TAG` to a commit SHA until tagged releases exist.

## Targets

| Target | What you get |
| ------ | ------------ |
| `stm32::compile_options` | `-mcpu`, `-mthumb`, `-ffreestanding`, warnings, C11 (pulled in by the others) |
| `stm32::startup` | Vector table, `isr_reset`, C runtime, crash dump. **No** linker script |
| `stm32::firmware` | `startup` + handoff MEMORY (`0x08001000`, footer hole) |
| `stm32::firmware_direct` | `startup` + full-flash MEMORY (`0x08000000`) |
| `stm32::malloc` | Opt-in `malloc`/`free`/`realloc`/`calloc` + `memcpy`/`memset` |
| `stm32::drivers` | USART, RCC, FLASH, CRC |

`stm32_target_image(<name> [LINKER_SCRIPT ...] [FOOTER] [PAD_TO ...] [DISASM] [SIZE_REPORT ...])`
is always available. It writes `.hex` / `.bin` next to the ELF (from the
ELF VMAs). `PAD_TO` / `FOOTER` also write `_packaged.bin` and
`_packaged.hex` (`PAD_TO` at `STM32_FLASH_BASE`, `FOOTER` at
`STM32_FW_BASE`). Use the packaged hex to program a debugger; the ELF hex
does not include padding or the CRC footer.

`FOOTER` runs `uv run --frozen --project <this-repo> append-footer`. The
consumer needs [uv](https://docs.astral.sh/uv/) on `PATH`; it uses this
repo's `pyproject.toml` from the fetched/submodule tree. Packaging does
**not** require building this repo as CMake root.

## Bootloader (opt-in)

FetchContent / `add_subdirectory` does **not** build the bootloader unless:

```cmake
set(STM32_BUILD_BOOTLOADER ON CACHE BOOL "" FORCE)
```

That creates the `bootloader` executable (via `stm32_add_bootloader()`).
Handoff firmware at `0x08001000` is only useful with **this** 4 KB image at
`0x08000000`.

When this repo **is** CMake root, the bootloader is always built. The option
only applies to FetchContent / `add_subdirectory` consumers.

IAP (UART update): also set `BOOTLOADER_IAP_ENABLE=ON` before adding the
package. Pins, protocol, and `fw-update`: [iap.md](iap.md).

## IRQ overrides

Define a strong symbol matching a weak alias in the device vector table:

```c
void isr_usart1(void)
{
    /* ... */
}
```

C011 IRQ names live in [device/stm32c011xx/vectors.c](../device/stm32c011xx/vectors.c).

## Cache options

Set before FetchContent / `add_subdirectory`.

| Variable | Default | Effect |
| -------- | ------- | ------ |
| `STM32_DEVICE` | `stm32c011xx` | Device pack under `device/` |
| `STM32_BUILD_BOOTLOADER` | OFF (FetchContent only) | Build `bootloader`; ignored when this repo is CMake root |
| `CRASH_DUMP_UART_ENABLE` | OFF | USART crash dump; pulls `stm32::drivers` into startup |
| `STARTUP_USART_BAUD_RATE` | 115200 | With clock, precomputes BRR |
| `STARTUP_USART_CLOCK_HZ` | 12000000 | Device-pack reset clock (HSI48 / 4 on C011) |
| `STARTUP_USART_POLL_LIMIT` | 100000 | UART poll budget |
| `MALLOC_STACK_MARGIN` | 256 | Heap/stack gap ([malloc.md](malloc.md)) |
| `BOOTLOADER_IAP_ENABLE` | OFF | UART firmware update |
| `BOOTLOADER_DEBUG_LOG_ENABLE` | OFF | Short `BL: ...` log strings |

Do **not** set `HOST_TESTS=ON` in a parent project expecting package targets.
That option is ignored unless this repo is the CMake root.

## Headers

Public APIs: `"usart.h"`, `"flash.h"`, `"rcc.h"`, `"crc.h"`, `"malloc.h"`,
`"system.h"`, `"startup.h"`, `"crash_dump.h"`. The register map is
`"device.h"` (selected pack). Do not include a part name from application
code unless you are extending that pack.

USART: `usart_console_init` / `usart_console_deinit` are this package's
IAP / crash-dump / debug UART (USART1 on PA0/PA1). `usart_8n1_poll_enable`
sets USART1 to 8-N-1 poll + FIFO and leaves pinmux to the caller.
`usart_write_*` / `usart_read_byte` / `usart_flush` talk to USART1.
