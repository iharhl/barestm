# barestm

barestm is a reusable C firmware package for STM32 microcontrollers. It provides
the startup code and hardware support needed to run your application directly on
the chip, without the standard C library (libc). You supply the application code
and choose the components it uses:

- **Startup and fault handling:** interrupt vectors, RAM initialization before
  `main()`, and crash dumps for diagnosing faults.
- **Hardware drivers:** serial communication (USART), flash memory, hardware CRC,
  clock/reset control, and watchdog timers.
- **Optional application services:** a heap allocator or preemptive task scheduler
  (RTOS), plus logging over USART or SEGGER RTT.
- **Optional bootloader:** verifies firmware before launching it and can receive
  firmware updates over a serial connection.

Firmware can boot directly, run after the bootloader, or use a custom memory layout
([boot options](#boot-options)). Add the package to your own CMake project through a git submodule or FetchContent;
the examples demonstrate standalone applications using its public targets.

Currently supports **STM32C011F6** (Cortex-M0+, 32 KB flash, 6 KB SRAM).

| Guide | Covers |
| --- | --- |
| [Examples](examples/README.md) | Runnable consumer projects and expected hardware results |
| [Consuming the package](docs/consume.md) | Toolchains, dependency setup, targets, and configuration options |
| [Boot and crash handling](docs/boot.md) | Boot sequence, boot data, and crash capture |
| [Footprint and performance](docs/footprint-and-performance.md) | Flash, SRAM, and RTOS timing of every image and build option |
| [Allocator](docs/malloc.md) / [RTOS](docs/rtos.md) ([design](docs/rtos-design.md)) | APIs and design |
| [UART IAP](docs/iap.md) | Update protocol, version policy, and recovery |
| [Host tools](tools/README.md) | Packaging, updater commands, and test contracts |
| [VS Code tooling](docs/vscode.md) | Repository presets, tasks, flashing, and debugging |
| [Porting](docs/porting.md) | Adding a device pack |

## Architecture

The implementation is kept lightweight and MCU-agnostic, so new MCUs can be
added later.

| Directory | Role |
| --------- | ---- |
| `core/` | Startup code that prepares memory before `main`, plus crash reporting and the shared linker layout |
| `services/` | Optional extras: a heap allocator and logging over a serial port or debugger |
| `rtos/` | Optional multitasking kernel |
| `device/<part>/` | Everything specific to one MCU: registers, memory sizes, interrupt list, build flags |
| `device/arch/<arch>/` | Code shared by all MCUs with the same CPU core: interrupt and CPU helpers ([consume.md](docs/consume.md#core-helpers)) and core startup |
| `drivers/` | Thin, chip-specific drivers for the serial port, clocks, flash, CRC and watchdogs |
| `bootloader/` | Checks the application image, starts it, and can optionally update it over a serial port |

### Boot options

An image is a single program linked to run from a fixed flash address. After a
reset, the chip starts the image at the beginning of flash, e.g. `0x08000000` on
the C011. That can be a firmware directly, or a bootloader that executes things
like firmware image validation, update, etc. and jumps to the firmware image.

You choose by linking one of the targets below. All of them include the same
startup code, which prepares memory and calls `main()`, so your application
code stays the same. They differ in where the image sits in flash, what starts
it, and whether it carries a footer with some metadata.

| | Direct reset | Bootloader handoff | Custom |
| --- | --- | --- | --- |
| Target | `barestm::firmware_direct` | `barestm::firmware_handoff` | `barestm::startup` |
| Linker script | `direct.ld` | `handoff.ld` | Yours, passed as `LINKER_SCRIPT` |
| Flash (on C011) | `0x08000000`, 32 KB | `0x08001000`, 28 KB minus 64 B | Whatever you set |
| Footer | None | Required | Not required |
| Started by | Hardware reset | Bootloader, after verification | Depends on placement |

Direct reset leaves all flash to the firmware but nothing checks it before it
runs. Bootloader handoff gives up some flash so that a damaged or partly
written image never runs, and it can add firmware updates. Setup:
[consume.md](docs/consume.md#bootloader-opt-in). What happens at each boot:
[boot.md](docs/boot.md#bootloader-handoff).

Custom only changes the memory map, for example to reserve flash for your own
data. An image at `0x08000000` boots like direct reset
([example](examples/custom_fw/)). Anywhere else, something else has to start it.

### Memory layout

Example memory layout for STM32C011F6 in bootloader handoff mode.

```
                    Flash (32 KB)
  0x08000000  +-------------------------+
              | Bootloader (4 KB)       |
  0x08000FFF  |                         |
  0x08001000  +-------------------------+
              | Firmware                |
              | (up to 28 KB - 64 B)    |
              |                         |
  0x08007FBF  |                         |
  0x08007FC0  +-------------------------+
              | Footer (64 B)           |
  0x08007FFF  +-------------------------+


                    SRAM (6 KB)
  0x20000000  +-----------------------+
              | Boot data (128 B)     |
  0x20000080  +-----------------------+
              | .data, .bss, .noinit  |
              +-----------------------+
              | Heap (if malloc)      |
              +-----------------------+
              | Stack                 |
  0x20001800  +-----------------------+
```

Every MEMORY map that defines RAM starts at `0x20000080` so `.data`/`.bss`
never touch the [boot data](docs/boot.md#boot-data). The bootloader and firmware
each use the rest of SRAM for themselves, so only the boot data carries across
the handoff.

## Development

ARM repository builds require `arm-none-eabi-gcc`, CMake 3.25+, Ninja, and
[uv](https://docs.astral.sh/uv/). uv handles footer packaging during the build
and the Python artifact tests. From the repository root:

```bash
uv sync --frozen
cmake --preset arm-gcc-debug
cmake --build --preset arm-gcc-debug
```

Optionally run the Python artifact integration tests after building:

```bash
ctest --preset arm-gcc-debug --output-on-failure
```

Host C unit tests use a native C compiler, CMake, and Ninja; they require neither
uv nor the ARM toolchain:

```bash
cmake --preset host-tests
cmake --build --preset host-tests
ctest --preset host-tests --output-on-failure
```

CI runs formatting checks, host tests, the repository's ARM configuration matrix,
and one Debug build per example. Artifact tests check layout, vectors, packaging,
and retained features; firmware is not executed on hardware.
`tests/stub_fw` provides dedicated CRT, VTOR, SVC, and fault fixtures.

## Format

[.clang-format](.clang-format) defines the tree style. clangd and the
Clang-Format extension use it automatically.

Format one file:

```bash
clang-format -i path/to/file.c
```

Or format all project C sources and headers:

```bash
find bootloader core device drivers examples rtos services tests \( -name '*.c' -o -name '*.h' \) \
  | xargs clang-format -i
```
