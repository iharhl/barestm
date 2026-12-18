# User guide consuming this package

This repo is a **source-tree** CMake package (`FetchContent` or
`add_subdirectory`). There is no `find_package` install. The ARM toolchain
must be set **before** the consumer's `project()`.

Supported devices:
- **STM32C011F6** (`STM32_DEVICE=stm32c011xx`, the default).


## Requirements

Use CMake 3.20+ and an ARM GCC toolchain. The example presets use Ninja.
Firmware footer packaging requires [uv](https://docs.astral.sh/uv/) on `PATH`.
The repository's own development presets require CMake 3.25+.

A CMake toolchain file tells CMake to use the ARM cross compiler instead of
your host compiler. You can use [this toolchain](../cmake/toolchain.cmake) or a
compatible one of your own. Your toolchain does not need any chip-specific
flags, because the package targets add them for you:

- `-mcpu` and `-mthumb` select the CPU core and its instruction set.
- `-ffreestanding` tells the compiler there is no operating system or full C
  library behind the code.

The package also does not use the standard C library; startup provides the few
functions it needs, such as `memcpy` and `memset`. Firmware targets and
`barestm_target_image()` therefore link with `-nostdlib`. That flag also drops
libgcc, the compiler's own helper routines (for example, integer division on
cores without a hardware divider), so the package links libgcc back in
explicitly.

The compiler version and optimization level are up to you.

## Setting up a project

Every project needs the barestm source and the ARM toolchain. Copy an example
to begin with working code, or start from scratch to add barestm to a project
of your own.

### Starting from an example

Each [example](../examples/README.md) is a standalone project with its own
preset.

1. Copy the example's directory, then add barestm to the copy. A submodule at
   `external/barestm` is recommended.
2. In the copied `CMakePresets.json`, point the preset at that checkout:

   ```json
   "cacheVariables": {
       "BARESTM_SOURCE_DIR": "${sourceDir}/external/barestm",
       "CMAKE_TOOLCHAIN_FILE": "${sourceDir}/external/barestm/cmake/toolchain.cmake",
       "CMAKE_BUILD_TYPE": "Debug"
   }
   ```

3. Configure and build:

   ```bash
   cmake --preset debug
   cmake --build --preset debug
   ```

### Starting from scratch

1. Add barestm as a submodule, which pins its version in your repository:

   ```bash
   git submodule add https://github.com/iharhl/barestm.git external/barestm
   ```

2. Create `CMakeLists.txt`. This image runs directly from reset, with no
   bootloader:

   ```cmake
   cmake_minimum_required(VERSION 3.20)
   project(my_fw C ASM)

   add_subdirectory(external/barestm)

   add_executable(app src/main.c)
   target_link_libraries(app PRIVATE barestm::firmware_direct)
   barestm_target_image(app)
   ```

3. Configure with the ARM toolchain and build:

   ```bash
   cmake -S . -B build/debug -G Ninja \
       -DCMAKE_TOOLCHAIN_FILE="$PWD/external/barestm/cmake/toolchain.cmake" \
       -DCMAKE_BUILD_TYPE=Debug
   cmake --build build/debug
   ```

To have the [bootloader](#bootloader-opt-in) start the image instead, use:

```cmake
set(BARESTM_BUILD_BOOTLOADER ON CACHE BOOL "")
add_subdirectory(external/barestm)

add_executable(app src/main.c)
target_link_libraries(app PRIVATE barestm::firmware_handoff)
barestm_target_image(app FOOTER)
```

### Using FetchContent

FetchContent downloads barestm during configure, so it stays out of your
repository. Replace `add_subdirectory(external/barestm)` with:

```cmake
include(FetchContent)
FetchContent_Declare(barestm
    GIT_REPOSITORY https://github.com/iharhl/barestm.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(barestm)
```

Keep any package options above this block.

The toolchain must be set before barestm is downloaded, so it cannot come from
the fetched source. Copy [cmake/toolchain.cmake](../cmake/toolchain.cmake) into
your project and pass that copy as `CMAKE_TOOLCHAIN_FILE`.

## Targets

| Target | What you get |
| ------ | ------------ |
| `barestm::compile_options` | `-mcpu`, `-mthumb`, `-ffreestanding`, warnings, C11, libgcc |
| `barestm::device` | `compile_options` + include paths for the device pack and its CPU core |
| `barestm::startup` | Vector table, `isr_reset`, C runtime, crash dump, `memcpy`/`memset`. **No** linker script |
| `barestm::firmware_handoff` | `startup` + linker script for an image at `0x08001000`, after the bootloader |
| `barestm::firmware_direct` | `startup` + linker script for an image at `0x08000000`, using all of flash |
| `barestm::malloc` | Opt-in `malloc`/`free`/`realloc`/`calloc` |
| `barestm::rtos_preempt` | Opt-in preemptive kernel |
| `barestm::drivers` | USART, RCC, FLASH, CRC, IWDG, WWDG |
| `barestm::log_usart` | Opt-in `LOG_*` debug logging over USART1 |
| `barestm::log_rtt` | Opt-in `LOG_*` debug logging over SEGGER RTT channel 0; fetches the SEGGER RTT sources at configure time |

## Images and flashing

`barestm_target_image()` turns a linked target into files you can flash:

```cmake
barestm_target_image(<name> [LINKER_SCRIPT <path>] [FOOTER] [PAD_TO <bytes>]
                     [DISASM] [SIZE_REPORT <bytes>])
```

| Option | Effect |
| ------ | ------ |
| `LINKER_SCRIPT` | Linker script to use. Not needed with `barestm::firmware_handoff` or `barestm::firmware_direct` |
| `FOOTER` | Add the CRC footer the [bootloader](#bootloader-opt-in) checks and write `_packaged.bin` and `_packaged.hex` |
| `PAD_TO` | Pad the image to this size with `0xFF` and write the same `_packaged` files. Cannot be combined with `FOOTER` |
| `DISASM` | Write a disassembly to `<name>.dis` |
| `SIZE_REPORT` | Print a size report after linking, for a flash partition of this size |

Every image gets `.elf`, `.hex` and `.bin` files in the build directory. Use the
ELF for symbols and the HEX or BIN with your flash tool. If an image has
`_packaged` files, flash those instead.

Optional J-Link targets ([`cmake/jlink.cmake`](../cmake/jlink.cmake)) require
`JLinkExe` on `PATH`. Add this call after creating the target to get a
`flash_app` build target:

```cmake
barestm_jlink_load(app ${STM32_FLASH_BASE})
```

## Bootloader (opt-in)

The bootloader sits in the first 4 KB of flash, at `0x08000000`. It checks the
firmware at `0x08001000` and starts it. Firmware linked with
`barestm::firmware_handoff` is only useful with **this** bootloader.

Set this before adding the package:

```cmake
set(BARESTM_BUILD_BOOTLOADER ON CACHE BOOL "")
```

That creates the `bootloader` executable ([`bootloader/CMakeLists.txt`](../bootloader/CMakeLists.txt)).

Handoff images **require** `FOOTER`. Without the footer the bootloader will not
jump, so `barestm_target_image()` fails configure if `barestm::firmware_handoff`
is linked, directly or through another target, without it. Direct-reset images do
not use a footer.

Footer packaging uses the package's uv environment, including when fetched.
Manual packaging: [tools/README.md](../tools/README.md#packaging).

To flash both images with J-Link, use their packaged files:

```cmake
barestm_jlink_load(bootloader ${STM32_FLASH_BASE} PACKAGED)
barestm_jlink_load(app ${STM32_FW_BASE} PACKAGED)
```

### UART updates (IAP)

Set `BL_IAP_ENABLED=ON` before adding the package. Pins, protocol, and recovery:
[iap.md](iap.md). Updater commands:
[tools/README.md](../tools/README.md#uart-update-iap).

## IRQ overrides

Define a strong symbol matching a weak alias in the device vector table:

```c
void isr_usart1(void)
{
    /* ... */
}
```

IRQ names live in `device/<device>/vectors.c`. An enabled IRQ without a handler
lands in `isr_default`, which captures a crash whose fault type is the exception
number. `isr_hardfault` and `isr_nmi` from the crash-dump entry are **weak**; a
consumer strong `isr_hardfault` replaces the dump capture. See
[crash capture](boot.md#crash-capture) for every capture path.

## Reset cause

Read why the chip reset with `bootdata_reset_cause()` from `"bootdata.h"`, and
check for a crash record with `crash_dump_present()` from `"crash_dump.h"`.
Together they tell you what happened:

| Dump present | Cause | Meaning |
| --- | --- | --- |
| yes | `IWDG` / `WWDG` | Crash captured and halted, then reset by the hardware watchdog |
| yes | `PIN` only | Crash captured and halted, then reset by NRST or a debugger |
| no | `WWDG` | WWDG timeout without capture: EWI off, IRQs masked, or a higher-priority handler stuck |
| no | `IWDG` | Hang caught by the IWDG |
| no | `SW` | Deliberate `system_reset()`, e.g. `bootdata_iap_enter()` |
| - | `POR` | Power-on: the dump and IAP request are invalidated |

Internal resets also drive NRST, so `PIN` usually accompanies the others.

## Cache options

Supply options as `-DNAME=VALUE` when configuring, or through `cacheVariables`
in your preset. Set package cache options before FetchContent / `add_subdirectory`.

| Variable | Default | Effect |
| -------- | ------- | ------ |
| `STM32_DEVICE` | `stm32c011xx` | Device pack under `device/` |
| `BARESTM_LTO` | ON | Release images from `barestm_target_image()` and `barestm::drivers` use LTO; a toolchain without LTO support turns it OFF with a warning. LTO cannot see names inside inline asm, so a C function called only from there needs `ATTR_USED` (`EXC_CHECKED_ISR` does this for its service) |
| `BARESTM_BUILD_BOOTLOADER` | OFF (consumers) | Build `bootloader`; ignored when this repo is CMake root |
| `CRASH_DUMP_UART_ENABLED` | OFF | UART crash dump on the [console](#usart); links `barestm::drivers` into startup. Without a running console the record waits in boot data for the bootloader |
| `CONSOLE_BAUD_RATE` | 115200 | USART1 console baud rate (crash dump, `log_usart`, IAP); BRR is precomputed from `SYSTEM_CORE_CLOCK_HZ` |
| `SYSTEM_CORE_CLOCK_HZ` | 12000000 | Reset HSISYS. Single source for USART BRR, IAP SysTick, and firmware SysTick |
| `CRASH_DUMP_UART_POLL_LIMIT` | 100000 | Per-wait UART poll budget for crash-dump output |
| `STACK_SIZE` | 256 | Main stack (MSP) reserve `[_eheap, _estack)` |
| `RTOS_TICK_HZ` | 1000 | Kernel SysTick rate; reload must fit in 24 bits |
| `RTOS_WDG_ENABLED` | OFF | Optional per-task software watchdog |
| `RTOS_TRACE_ENABLED` | OFF | Kernel [trace hooks](rtos.md#tracing) from the application's `rtos_trace_config.h` |
| `BL_IAP_ENABLED` | OFF | UART firmware update |
| `BL_DEBUG_LOG` | `none` | Bootloader log: `none/usart/rtt` (`usart` links `barestm::log_usart`, `rtt` links `barestm::log_rtt` into the bootloader) |
| `RTT_BUFFER_SIZE` | 256 | RTT output buffer bytes (at least 2); maximum write size is buffer size minus one |
| `RTT_UP_BUFFERS` | 1 | RTT up buffers. Channel 0 is for the log, others are set up by application with `SEGGER_RTT_ConfigUpBuffer()` |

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
| | `irq_restore_sync` | `irq_restore` plus ISB: an interrupt it unmasks is taken before the next instruction |
| | `irq_disable`, `irq_enable` | Explicit global mask/unmask |
| | `nvic_enable_irq`, `nvic_disable_irq` | Gate one device IRQ line (`*_IRQn` from `device.h`) |
| | `nvic_clear_pending_irq` | Drop a request the NVIC holds for one line, e.g. one raised while setting up its peripheral |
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
| RCC | [`rcc.h`](../drivers/rcc.h) | Peripheral clock gates and LSE (32.768 kHz) |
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

### WWDG early warning

With `ewi = true`, the driver's own `isr_wwdg` handles the early-warning
interrupt; the application must not define `isr_wwdg`. The handler clears
the flag, feeds once with `WWDG_EWI_FEED` (17 ticks until reset), then calls
`wwdg_ewi_cb()`:

```c
bool wwdg_ewi_cb(void)
{
    motor_off();  /* put outputs into a safe state */
    return false; /* false: capture a crash; true: resume */
}
```

The weak default returns false, so the early warning is captured as a crash
(WWDG exception number, `aux` = `WWDG_CRASH_EWI`, with the interrupted PC
and registers) and the CPU halts until the WWDG resets it. Return true to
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
Each extra up buffer from `RTT_UP_BUFFERS` adds 24 B to the control block,
plus the storage the application gives it.
The control block is in `.bss` and initializes on the first write after
the C runtime starts. Bootloader and firmware reuse the same SRAM, so the
handoff or a reset can overwrite unread bootloader logs; no persistent log
region is reserved.
