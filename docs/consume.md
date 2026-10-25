# Consuming this package

This repo is a **source-tree** CMake package (`FetchContent` or
`add_subdirectory`). There is no `find_package` install. The ARM toolchain
must be set **before** the consumer's `project()`.

Supported device: **STM32C011F6** (`STM32_DEVICE=stm32c011xx`, the default).

Runnable projects and hardware checks: [Examples](../examples/README.md).

## Requirements

Use CMake 3.20+ and an ARM GCC toolchain. The example presets use Ninja;
CRC-footer packaging requires [uv](https://docs.astral.sh/uv/) on `PATH`.
The repository's own development presets require CMake 3.25+.

You can use [this toolchain](../cmake/toolchain.cmake) or a compatible one of your
own. Package targets supply the CPU/Thumb and freestanding flags;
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
target_link_libraries(app PRIVATE barestm::firmware_handoff)
barestm_target_image(app FOOTER)
```

Enable the [bootloader](#bootloader-opt-in) if it is not already provided.
For a custom MEMORY map:

```cmake
target_link_libraries(app PRIVATE barestm::startup)
barestm_target_image(app LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld)
```

The custom script must `INCLUDE sections.ld` (and, for C011, `INCLUDE ivt.ld`).
RAM origin is `0x20000080` so the 128-byte boot-data region at SRAM base
([architecture](architecture.md#boot-data)) is never part of `.data`/`.bss`. See [examples/custom_fw/linker.ld](../examples/custom_fw/linker.ld).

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
target_link_libraries(app PRIVATE barestm::firmware_handoff)
barestm_target_image(app FOOTER)
```

## Targets

| Target | What you get |
| ------ | ------------ |
| `barestm::compile_options` | `-mcpu`, `-mthumb`, `-ffreestanding`, warnings, C11, libgcc |
| `barestm::device` | `compile_options` + include paths for the device pack and its CPU core |
| `barestm::startup` | Vector table, `isr_reset`, C runtime, crash dump, `memcpy`/`memset`. **No** linker script |
| `barestm::firmware_handoff` | `startup` + handoff MEMORY (`0x08001000`, footer hole) |
| `barestm::firmware_direct` | `startup` + full-flash MEMORY (`0x08000000`) |
| `barestm::malloc` | Opt-in `malloc`/`free`/`realloc`/`calloc` (`"malloc.h"`) |
| `barestm::rtos_preempt` | Opt-in preemptive kernel (static tasks, ceiling mutex, ISR sem) |
| `barestm::drivers` | USART, RCC, FLASH, CRC, IWDG, WWDG |
| `barestm::log` | `"log.h"` only: `LOG_*` compile to nothing until a backend below is linked |
| `barestm::log_usart` | Opt-in `LOG_*` debug logging over USART1 (`"log.h"`) |
| `barestm::log_rtt` | Opt-in `LOG_*` debug logging over SEGGER RTT channel 0 (`"log.h"`, `"log_rtt.h"`); fetches the SEGGER RTT sources at configure time |

## Images and flashing

`barestm_target_image(<name> [LINKER_SCRIPT ...] [FOOTER] [PAD_TO ...] [DISASM] [SIZE_REPORT ...])`
generates `.hex` / `.bin` next to the ELF, using its load addresses.
`PAD_TO` / `FOOTER` also generate `_packaged.bin` and `_packaged.hex`, at
`STM32_FLASH_BASE` / `STM32_FW_BASE` respectively. Program the packaged images
when using padding or a CRC footer.

Handoff images (`barestm::firmware_handoff`) **require** `FOOTER`. Without the CRC
footer the bootloader will not jump. `barestm_target_image` fails configure
if that target is linked, directly or through another target, without `FOOTER`. Direct-reset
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

That creates the `bootloader` executable ([`bootloader/CMakeLists.txt`](../bootloader/CMakeLists.txt)).
Handoff firmware at `0x08001000` is only useful with **this** 4 KB image at
`0x08000000`.

When this repo **is** CMake root, the bootloader is always built. The option
only applies to FetchContent / `add_subdirectory` consumers.

IAP (UART update): also set `BL_IAP_ENABLED=ON` before adding the
package. Pins, protocol, and recovery: [iap.md](iap.md).
Updater commands: [tools/README.md](../tools/README.md#uart-update-iap).

Firmware can request the bootloader IAP listen loop without a fault:

```c
#include "bootdata.h"

bootdata_iap_enter(); /* writes BOOTDATA_IAP_MAGIC, then system_reset() */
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
An enabled IRQ without a handler lands in `isr_default`, which captures a
crash whose fault type is the exception number (16 + IRQ number).
`isr_hardfault` and `isr_nmi` from the crash-dump entry are **weak**; a
consumer strong `isr_hardfault` replaces the dump capture. See
[crash capture](architecture.md#crash-capture) for every capture path.

## Reset cause

`isr_reset` records why the chip reset before the C runtime starts:
`bootdata_init()` maps the device flags to portable
`RESET_CAUSE_*` bits, stores them in the [boot data](architecture.md#boot-data)
and clears the flags. With a bootloader, the bootloader records them and
the firmware keeps that value. Read it with `bootdata_reset_cause()` from
`"bootdata.h"`; read the crash record with `crash_dump_present()` from
`"crash_dump.h"`.

| Dump present | Cause | Meaning |
| --- | --- | --- |
| yes | `IWDG` / `WWDG` | Crash captured and halted, then reset by the hardware watchdog |
| yes | `PIN` only | Crash captured and halted, then reset by NRST or a debugger |
| no | `WWDG` | WWDG timeout without capture: EWI off, IRQs masked, or a higher-priority handler stuck |
| no | `IWDG` | Hang caught by the IWDG (no early interrupt on C011) |
| no | `SW` | Deliberate `system_reset()`, e.g. `bootdata_iap_enter()` |
| - | `POR` | Power-on: the dump and IAP request are invalidated |

Internal resets also drive NRST, so `PIN` usually accompanies the others.

## Cache options

Supply options as `-DNAME=VALUE` when configuring, or through `cacheVariables`
in your preset. Set package cache options before FetchContent / `add_subdirectory`.

With the supplied toolchain, `CMAKE_BUILD_TYPE=Debug` uses `-Og` and `Release`
uses `-Os` with link-time optimization (`BARESTM_LTO`);
`DEBUG_OPTIMIZATION=-O0` enables full line stepping in Debug.
`CMAKE_EXPORT_COMPILE_COMMANDS=ON` generates an editor compilation database.
Use separate build directories to retain multiple configurations.

| Variable | Default | Effect |
| -------- | ------- | ------ |
| `STM32_DEVICE` | `stm32c011xx` | Device pack under `device/` |
| `BARESTM_LTO` | ON | Release images from `barestm_target_image()` and `barestm::drivers` use LTO; a toolchain without LTO support turns it OFF with a warning. LTO cannot see names inside inline asm, so a C function called only from there needs `ATTR_USED` (`EXC_CHECKED_ISR` does this for its service) |
| `BARESTM_BUILD_BOOTLOADER` | OFF (consumers) | Build `bootloader`; ignored when this repo is CMake root |
| `CRASH_DUMP_UART_ENABLED` | OFF | UART crash dump on the [console](#usart); links `barestm::drivers` into startup. Without a running console the record waits in boot data for the bootloader |
| `CONSOLE_BAUD_RATE` | 115200 | USART1 console baud rate (crash dump, `log_usart`, IAP); BRR is precomputed from `SYSTEM_CORE_CLOCK_HZ` |
| `SYSTEM_CORE_CLOCK_HZ` | 12000000 | Reset HSISYS (HSI48 / 4 on C011). Single source for USART BRR, IAP SysTick, and firmware SysTick |
| `CRASH_DUMP_UART_POLL_LIMIT` | 100000 | Per-wait UART poll budget for crash-dump output |
| `STACK_MARGIN` | 256 | Bytes below `_estack` reserved for MSP; the heap ends there (`_eheap`, [malloc.md](malloc.md)) |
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

Header-only CPU and system helpers from `device/arch/<arch>/` and `core/`. `barestm::startup` and
`barestm::drivers` link `barestm::device`, so `barestm::firmware_handoff`,
`barestm::firmware_direct` and `barestm::drivers` consumers get them with no
extra target.

| Header | API | Purpose |
| ------ | --- | ------- |
| [`cpu.h`](../device/arch/armv6m/cpu.h) | `cpu_nop`, `cpu_wfi`, `cpu_wfe`, `cpu_sev` | Hint instructions: idle/sleep and event wake-up |
| | `cpu_dmb`, `cpu_dsb`, `cpu_isb` | Memory and instruction barriers |
| | `cpu_bkpt` | Software breakpoint |
| | `cpu_get/set_primask`, `cpu_get/set_control`, `cpu_get_ipsr` | Interrupt mask, stack/privilege mode, active exception |
| | `cpu_get/set_msp`, `cpu_get/set_psp` | Main and process stack pointers |
| [`interrupts.h`](../device/arch/armv6m/interrupts.h) | `irq_save`, `irq_restore` | Nest-safe critical sections (PRIMASK) |
| | `irq_disable`, `irq_enable` | Explicit global mask/unmask |
| | `nvic_enable_irq`, `nvic_disable_irq` | Gate one device IRQ line (`*_IRQn` from `device.h`) |
| [`system.h`](../core/system.h) | `system_halt`, `system_reset` | Deliberate stop with IRQs masked; request a system reset |
| | `system_panic` | Report a detected bug: capture a crash, then halt |
| [`crash_dump.h`](../core/crash_dump.h) | `crash_dump_capture(type, aux)` | Report a detected failure with the caller's `CRASH_FAULT_*` and `aux`, then halt |
| [`exc_isr.h`](../device/arch/armv6m/exc_isr.h) | `EXC_CHECKED_ISR(isr, service)` | Interrupt handled in C that may end in a crash capture with the interrupted frame |
| [`compiler.h`](../core/compiler.h) | `ATTR_*` attributes, `ASM_STRINGIFY` | Toolchain attributes and asm string helpers |

Each `cpu_*` helper inlines to a single instruction. Usage notes for each helper
are in the header comments. Consumer projects must enable `ASM`
(`project(my_fw C ASM)`): the package's exception entry is a `.S` file.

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
IAP / crash-dump / debug UART (USART1 on PA0/PA1). Nothing starts it at
reset: call `usart_console_init(CONSOLE_USART_BRR)` in `main()` before
`LOG_*` output or a crash report; the bootloader does this itself. `LOG_*`
writes wait without limit, so they hang if the console was never started.
`usart_enable` sets USART1 to 8-N-1 poll + FIFO and leaves pinmux
to the caller.
`usart_write_*` / `usart_read_byte` / `usart_flush` talk to USART1.

### WWDG early warning

With `ewi = 1`, the driver's own `isr_wwdg` handles the early-warning
interrupt; the application must not define `isr_wwdg`. The handler clears
the flag, feeds once with `WWDG_EWI_FEED` (17 ticks until reset), then calls
`wwdg_ewi_cb()`:

```c
int wwdg_ewi_cb(void)
{
    motor_off();  /* put outputs into a safe state */
    return 0;     /* 0: capture a crash; nonzero: resume */
}
```

The weak default returns 0, so the early warning is captured as a crash
(WWDG exception number, `aux` = `WWDG_CRASH_EWI`, with the interrupted PC
and registers) and the CPU halts until the WWDG resets it. Return nonzero to
resume; the application must then keep feeding inside the window, and the
window must be at least `WWDG_EWI_FEED`, or its next regular feed lands too
early and resets.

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

Channel 0 has one up and one down buffer. At the default `RTT_BUFFER_SIZE`
of 256 the storage is 344 B: a 72 B control block, the 256 B output buffer
(one byte is reserved to tell full from empty), and a 16 B input buffer.
The control block is in `.bss` and initializes on the first write after
the C runtime starts. Bootloader and firmware reuse the same SRAM, so the
handoff or a reset can overwrite unread bootloader logs; no persistent log
region is reserved.
