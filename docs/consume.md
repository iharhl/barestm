# Consuming this package

This repo is a **source-tree** CMake package (`FetchContent` or
`add_subdirectory`). There is no `find_package` install. The ARM toolchain
must be set **before** the consumer's `project()`.

Supported device: **STM32C011F6** (`STM32_DEVICE=stm32c011xx`, the default).

Runnable projects and hardware checks: [Examples](../example/README.md).

## Requirements

Use CMake 3.20+ and an ARM GCC toolchain. The example presets use Ninja;
CRC-footer packaging requires [uv](https://docs.astral.sh/uv/) on `PATH`.
The repository's own development presets require CMake 3.25+.

You can use [this toolchain](../cmake/toolchain.cmake) or a compatible one of your
own. Package targets supply CPU/Thumb, freestanding, and memory-builtin flags;
firmware targets and `barestm_target_image()` enforce `-nostdlib` and explicitly
link libgcc. Compiler version and optimization remain consumer choices.

## Starting from an example

Copy the example's sources and CMakeLists; `custom_fw` also needs `linker.ld`.
Configure with `-DBARESTM_SOURCE_DIR=/path/to/barestm` to select your checkout or
submodule. Update `CMAKE_TOOLCHAIN_FILE` in the copied preset, or supply it on
the command line as shown below.

## Submodule (recommended)

Add barestm at `external/barestm`, then create `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_fw C ASM)

add_subdirectory(external/barestm)

add_executable(app src/main.c)
target_link_libraries(app PRIVATE barestm::firmware_direct)
barestm_target_image(app)
```

Select the toolchain when configuring:

```bash
cmake -S . -B build/debug -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/external/barestm/cmake/toolchain.cmake" \
    -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
```

For bootloader handoff, replace the link/image calls with:

```cmake
target_link_libraries(app PRIVATE barestm::firmware)
barestm_target_image(app FOOTER)
```

Enable the [bootloader](#bootloader-opt-in) if it is not already provided.
For a custom MEMORY map:

```cmake
target_link_libraries(app PRIVATE barestm::startup)
barestm_target_image(app LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld)
```

The custom script must `INCLUDE sections.ld` (and, for C011, `INCLUDE ivt.ld`).
RAM origin is `0x20000080` so the 128-byte crash dump at SRAM base is never
part of `.data`/`.bss`. See [example/custom_fw/linker.ld](../example/custom_fw/linker.ld).

## FetchContent

`FetchContent_MakeAvailable` usually runs **after** `project()`, so you cannot
discover `cmake/toolchain.cmake` from the fetched tree on the first configure.
Give the consumer its own Generic `arm-none-eabi` toolchain (this repo's
[cmake/toolchain.cmake](../cmake/toolchain.cmake) is MCU-agnostic; `-mcpu`
comes from `barestm::compile_options`), then:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_fw C ASM)

include(FetchContent)
# Set cache options BEFORE MakeAvailable.
set(STM32_DEVICE stm32c011xx CACHE STRING "")
set(BARESTM_BUILD_BOOTLOADER ON CACHE BOOL "")

FetchContent_Declare(barestm
    GIT_REPOSITORY https://github.com/iharhl/barestm.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(barestm)

add_executable(app src/main.c)
target_link_libraries(app PRIVATE barestm::firmware)
barestm_target_image(app FOOTER)
```

## Targets

| Target | What you get |
| ------ | ------------ |
| `barestm::compile_options` | `-mcpu`, `-mthumb`, `-ffreestanding`, `-fno-builtin-memcpy/memset`, warnings, C11, libgcc |
| `barestm::startup` | Vector table, `isr_reset`, C runtime, crash dump, `memcpy`/`memset`. **No** linker script |
| `barestm::firmware` | `startup` + handoff MEMORY (`0x08001000`, footer hole) |
| `barestm::firmware_direct` | `startup` + full-flash MEMORY (`0x08000000`) |
| `barestm::malloc` | Opt-in `malloc`/`free`/`realloc`/`calloc` (`"malloc.h"`) |
| `barestm::rtos_preempt` | Opt-in preemptive kernel (static tasks, ceiling mutex, ISR sem) |
| `barestm::drivers` | USART, RCC, FLASH, CRC, IWDG, WWDG |
| `barestm::log_usart` | Opt-in `LOG_*` debug logging over USART1 (`"log.h"`) |
| `barestm::log_rtt` | Opt-in `LOG_*` debug logging over SEGGER RTT channel 0 (`"log.h"`, `"log_rtt.h"`); fetches the SEGGER RTT sources at configure time |

## Images and flashing

`barestm_target_image(<name> [LINKER_SCRIPT ...] [FOOTER] [PAD_TO ...] [DISASM] [SIZE_REPORT ...])`
generates `.hex` / `.bin` next to the ELF, using its load addresses.
`PAD_TO` / `FOOTER` also generate `_packaged.bin` and `_packaged.hex`, at
`STM32_FLASH_BASE` / `STM32_FW_BASE` respectively. Program the packaged images
when using padding or a CRC footer.

Handoff images (`barestm::firmware`) **require** `FOOTER`. Without the CRC
footer the bootloader will not jump. `barestm_target_image` fails configure
if that target is linked without `FOOTER`. Direct-reset
(`barestm::firmware_direct`) does not use a footer.

Footer packaging uses the package's uv environment, including when fetched.
Manual packaging: [tools/README.md](../tools/README.md#packaging).

Use the ELF for symbols and the HEX/BIN with your flash tool. Optional J-Link
targets ([`cmake/jlink.cmake`](../cmake/jlink.cmake)) require `JLinkExe` on `PATH`.
Add these calls after creating the targets:

```cmake
barestm_jlink_load(app ${STM32_FLASH_BASE})       # direct-reset image
```

For a bootloader/handoff pair:

```cmake
barestm_jlink_load(bootloader ${STM32_FLASH_BASE} PACKAGED)
barestm_jlink_load(app ${STM32_FW_BASE} PACKAGED)
```

Each call creates a `flash_<target>` build target.

## Bootloader (opt-in)

FetchContent / `add_subdirectory` does **not** build the bootloader unless:

```cmake
set(BARESTM_BUILD_BOOTLOADER ON CACHE BOOL "")
```

That creates the `bootloader` executable (via `barestm_add_bootloader()`).
Handoff firmware at `0x08001000` is only useful with **this** 4 KB image at
`0x08000000`.

When this repo **is** CMake root, the bootloader is always built. The option
only applies to FetchContent / `add_subdirectory` consumers.

IAP (UART update): also set `BL_IAP_ENABLED=ON` before adding the
package. Pins, protocol, and recovery: [iap.md](iap.md).
Updater commands: [tools/README.md](../tools/README.md#uart-update-iap).

Firmware can request the bootloader IAP listen loop without a fault:

```c
#include "crash_dump.h"

crash_dump_request_iap(); /* writes IAP_REQUEST_MAGIC, then system_reset() */
```

## IRQ overrides

Define a strong symbol matching a weak alias in the device vector table:

```c
void isr_usart1(void)
{
    /* ... */
}
```

C011 IRQ names live in [device/stm32c011xx/vectors.c](../device/stm32c011xx/vectors.c).
`isr_hardfault` and `isr_nmi` from the crash-dump entry are **weak**; a
consumer strong `isr_hardfault` replaces the dump capture.

## Reset cause

`isr_reset` records why the chip reset before the C runtime starts:
`crash_dump_record_reset_cause()` maps the device flags to portable
`RESET_CAUSE_*` bits, stores them in the crash record and clears the
flags. With a bootloader, the bootloader records them and the firmware
keeps that value. Read it with `crash_dump_reset_cause()`.

| Dump present | Cause | Meaning |
| --- | --- | --- |
| yes | `IWDG` / `WWDG` | Crash captured and halted, then reset by the hardware watchdog |
| yes | `PIN` only | Crash captured and halted, then reset by NRST or a debugger |
| yes | `SW` | Crash captured, then reset by the capture (`RESET_ON_CRASH`) |
| no | `WWDG` | WWDG timeout without capture: EWI off, IRQs masked, or a higher-priority handler stuck |
| no | `IWDG` | Hang caught by the IWDG (no early interrupt on C011) |
| no | `SW` | Deliberate `system_reset()`, e.g. `crash_dump_request_iap()` |
| - | `POR` | Power-on: the dump and IAP request are invalidated |

Internal resets also drive NRST, so `PIN` usually accompanies the others.

## Cache options

Supply options as `-DNAME=VALUE` when configuring, or through `cacheVariables`
in your preset. Set package cache options before FetchContent / `add_subdirectory`.

With the supplied toolchain, `CMAKE_BUILD_TYPE=Debug` uses `-Og` and `Release`
uses `-Os`; `DEBUG_OPTIMIZATION=-O0` enables full line stepping in Debug.
`CMAKE_EXPORT_COMPILE_COMMANDS=ON` generates an editor compilation database.
Use separate build directories to retain multiple configurations.

| Variable | Default | Effect |
| -------- | ------- | ------ |
| `STM32_DEVICE` | `stm32c011xx` | Device pack under `device/` |
| `BARESTM_BUILD_BOOTLOADER` | OFF (consumers) | Build `bootloader`; ignored when this repo is CMake root |
| `CRASH_DUMP_UART_ENABLED` | OFF | UART crash dump; pulls `barestm::drivers` into startup |
| `RESET_ON_CRASH` | OFF | Reset after a crash capture instead of halting |
| `STARTUP_USART_BAUD_RATE` | 115200 | With `SYSTEM_CORE_CLOCK_HZ`, precomputes BRR |
| `SYSTEM_CORE_CLOCK_HZ` | 12000000 | Reset HSISYS (HSI48 / 4 on C011). Single source for USART BRR, IAP SysTick, and firmware SysTick |
| `STARTUP_USART_POLL_LIMIT` | 100000 | UART poll budget |
| `STACK_MARGIN` | 256 | Bytes below `_estack` for MSP (linker `_stack_margin`); heap ends at the same gap ([malloc.md](malloc.md), [rtos.md](rtos.md)) |
| `RTOS_TICK_HZ` | 1000 | Kernel SysTick rate; reload must fit in 24 bits |
| `RTOS_WDG_ENABLED` | OFF | Optional per-task software watchdog |
| `BL_IAP_ENABLED` | OFF | UART firmware update |
| `BL_DEBUG_LOG` | `none` | Bootloader log: `none/usart/rtt` (`usart` links `barestm::log_usart`, `rtt` links `barestm::log_rtt` into the bootloader) |
| `RTT_BUFFER_SIZE` | 256 | RTT output buffer bytes (at least 2); maximum write size is buffer size minus one |

Malloc and RTOS cannot share an image; see [RTOS constraints](rtos.md#opting-in).
Choose one logging backend per image: linking both `barestm::log_usart` and
`barestm::log_rtt` causes a compile error.

Do **not** set `HOST_TESTS=ON` in a parent project expecting package targets.
That option is ignored unless this repo is the CMake root.

## Core helpers

Header-only CPU and system helpers from `core/`. They are on the include path
of every `barestm::startup` consumer (`barestm::firmware`,
`barestm::firmware_direct`), so no extra target is needed.

| Header | API | Purpose |
| ------ | --- | ------- |
| [`cpu.h`](../core/cpu.h) | `cpu_nop`, `cpu_wfi`, `cpu_wfe`, `cpu_sev` | Hint instructions: idle/sleep and event wake-up |
| | `cpu_dmb`, `cpu_dsb`, `cpu_isb` | Memory and instruction barriers |
| | `cpu_bkpt` | Software breakpoint |
| | `cpu_get/set_primask`, `cpu_get/set_control`, `cpu_get_ipsr` | Interrupt mask, stack/privilege mode, active exception |
| | `cpu_get/set_msp`, `cpu_get/set_psp` | Main and process stack pointers |
| [`interrupts.h`](../core/interrupts.h) | `irq_save`, `irq_restore` | Nest-safe critical sections (PRIMASK) |
| | `irq_disable`, `irq_enable` | Explicit global mask/unmask |
| [`system.h`](../core/system.h) | `system_halt`, `system_reset` | Stop with IRQs masked; request a system reset |
| [`compiler.h`](../core/compiler.h) | `ATTR_*` attributes, `ASM_STRINGIFY` | Toolchain attributes and asm string helpers |

Each `cpu_*` helper inlines to a single instruction. Usage notes for each helper
are in the header comments.

## Drivers

Link `barestm::drivers` and include the corresponding header below.
Include `device.h` for the selected MCU's register map.

| Driver | Header | Purpose |
| ------ | ------ | ------- |
| USART | [`usart.h`](../drivers/usart.h) | Polling USART1 transmit/receive and console setup |
| RCC | [`rcc.h`](../drivers/rcc.h) | Peripheral clock gates and reset-cause flags |
| FLASH | [`flash.h`](../drivers/flash.h) | Flash unlock, page erase, programming, and lock |
| CRC | [`crc.h`](../drivers/crc.h) | Hardware CRC-32/MPEG2 calculation |
| IWDG | [`iwdg.h`](../drivers/iwdg.h) | Independent LSI watchdog; reset when feeds stop |
| WWDG | [`wwdg.h`](../drivers/wwdg.h) | PCLK watchdog; reset on early or late feeds; optional EWI crash capture |

### USART

`usart_console_init` / `usart_console_deinit` are this package's
IAP / crash-dump / debug UART (USART1 on PA0/PA1). `usart_8n1_poll_enable`
sets USART1 to 8-N-1 poll + FIFO and leaves pinmux to the caller.
`usart_write_*` / `usart_read_byte` / `usart_flush` talk to USART1.

## RTT logging

Link `barestm::log_rtt` and include `log.h`. The SEGGER RTT sources are
fetched at configure time via FetchContent from SEGGER's official GitHub
mirror during package configuration, even when RTT logging is not linked.
First configure needs network; later reconfigures reuse the checkout.
For offline configuration, set `FETCHCONTENT_SOURCE_DIR_SEGGER_RTT=/path/to/RTT`
to an existing checkout. Buffer sizing is listed under [cache options](#cache-options).

Writes never wait for a debugger. Each call is accepted whole or dropped
when it does not fit; lines built with multiple calls can be incomplete or
interleaved. Submit a complete record in one `LOG_TEXT`/`LOG_TEXT_N` call
when record atomicity matters. `LOG_FLUSH()` is a no-op for RTT.
