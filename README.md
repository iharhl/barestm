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

Firmware can boot directly, run after the bootloader, or use a custom memory layout.
Add the package to your own CMake project through a git submodule or FetchContent;
the examples demonstrate standalone applications using its public targets.

Currently supports **STM32C011F6** (Cortex-M0+, 32 KB flash, 6 KB SRAM).

| Guide | Covers |
| --- | --- |
| [Examples](examples/README.md) | Runnable consumer projects and expected hardware results |
| [Consuming the package](docs/consume.md) | Toolchains, dependency setup, targets, and configuration options |
| [Architecture](docs/architecture.md) | Layers, memory layout, and reset/handoff |
| [Memory usage](docs/memory-usage.md) | Flash and SRAM of every image and build option |
| [Allocator](docs/malloc.md) / [RTOS](docs/rtos.md) ([design](docs/rtos-design.md)) | APIs and design |
| [UART IAP](docs/iap.md) | Update protocol, version policy, and recovery |
| [Host tools](tools/README.md) | Packaging, updater commands, and test contracts |
| [VS Code tooling](docs/vscode.md) | Repository presets, tasks, flashing, and debugging |
| [Porting](docs/porting.md) | Adding a device pack |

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
