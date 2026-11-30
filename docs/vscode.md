# VSCode tooling guide

The repository's editor setup serves the bootloader, stub firmware, and host tests.
Install [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools)
and the [repository build dependencies](../README.md#development).
On-target debugging also requires
[Cortex-Debug](https://marketplace.visualstudio.com/items?itemName=marus25.cortex-debug)
and J-Link.

## CMake Tools

Use **Select Configure Preset**, **Configure**, **Build**, then **Run Tests**.
**Build Target** selects an individual target; **Run Workflow** chains operations.

### Configure presets

| Preset | Output directory | Purpose |
| --- | --- | --- |
| `arm-gcc-debug` | `build/debug` | Debug with `-Og` |
| `arm-gcc-debug-o0` | `build/debug-o0` | Debug with `-O0` for full line stepping |
| `arm-gcc-debug-diag` | `build/debug-diag` | Debug, UART crash reports, bootloader USART logging |
| `arm-gcc-debug-diag-rtt` | `build/debug-diag-rtt` | Debug, bootloader RTT logging, UART crash reports off |
| `arm-gcc-release` | `build/release` | Release with `-Os` and LTO |
| `arm-gcc-release-diag` | `build/release-diag` | Release with UART diagnostics |
| `arm-gcc-release-diag-rtt` | `build/release-diag-rtt` | Release with RTT diagnostics |
| `arm-gcc-release-iap` | `build/release-iap` | Release with UART firmware updates |
| `host-tests` | `build/host-tests` | Host Unity tests; no ARM toolchain |

Switching to `host-tests` changes the whole configure graph. Choose the preset
for the project you are building. Package settings are documented in the
[consumption guide](consume.md#cache-options).

### Workflow presets

| Workflow | Steps |
| --- | --- |
| `arm-debug` | Configure, build, test `arm-gcc-debug` |
| `arm-debug-diag` | Configure, build `arm-gcc-debug-diag` |
| `arm-release` | Configure, build, test `arm-gcc-release` |
| `host-tests` | Configure, build, test `host-tests` |

### Build targets

| Target | Purpose |
| --- | --- |
| `bootloader` | Bootloader and padded images |
| `stub_fw` | Test firmware and CRC-packaged images |
| `cppcheck` | Standalone static analysis |
| `size` | Bootloader and stub firmware size report |
| `flash_bootloader` | Program the packaged bootloader |
| `flash_fw` | Program packaged stub firmware |
| `flash_all` | Program both images |
| `erase` | Mass erase |
| `rtt` | Log RTT channel 0 to the build directory's `rtt.log`; Ctrl+C stops it |

Flash/erase targets require `JLinkExe` on `PATH`; `rtt` requires
`JLinkRTTLogger`. Consumer flashing helpers are in
[consume.md](consume.md#images-and-flashing).

## Tasks

**Tasks: Run Task** offers the helpers below. `Cmd/Ctrl+Shift+B` runs
**ARM: Build**; the default test task is **Test All (ARM + Host)**.

| Task | Action |
| --- | --- |
| **ARM: Build** | Pick an ARM preset and configure/build it |
| **ARM: Test** | Pick Debug or Release and configure/build/test it |
| **ARM: Cppcheck**, **ARM: Size report** | Build, then run the requested target |
| **ARM: Flash all (J-Link)**, **ARM: Flash bootloader (J-Link)** | Build, then flash |
| **ARM: Erase (J-Link)** | Erase without rebuilding |
| **Host: Build (unit tests)**, **Host: Test (unit)** | Build or build/test `host-tests` |
| **Format: clang-format** | Format C sources and headers |
| **Test All (ARM + Host)** | Run ARM integration and host unit tests in parallel |

Flash, size, and cppcheck tasks operate on `build/debug`. Their build dependency
prompts for a preset: choose `arm-gcc-debug` so the paths match.

## Run and Debug

Choose a configuration in **Run and Debug** and start it. Launch configurations
run **ARM: Build** first; select the preset matching their ELF paths.
Cortex-Debug's **Peripherals** view decodes the device registers from ST's
SVD (mine is at the default STM32CubeCLT 1.19.0 location). Change `svdFile`
if yours is elsewhere. The SVD has no core registers (SCB, NVIC, SysTick).

| Configuration | Programs | Stops at | Build preset |
| --- | --- | --- | --- |
| **Debug stub_fw via bootloader (J-Link)** | Both packaged HEX files | Stub `main` | `arm-gcc-debug` |
| **Debug bootloader (J-Link)** | Packaged bootloader HEX | Bootloader `main` | `arm-gcc-debug` |
| **Debug bootloader w/ RTT (J-Link)** | Both packaged HEX files | Bootloader `main` | `arm-gcc-debug-diag-rtt` |
| **Attach (J-Link)** | Nothing; no reset | Current location | Existing Debug build |

Reset enters the bootloader; stub `main` runs after verification and handoff.
To debug a HardFault, add a function breakpoint on `isr_hardfault`. It stops
before [crash capture](boot.md#crash-capture) moves SP to its own
stack, so the backtrace still reaches the faulting code.
For `-O0` stepping, build `arm-gcc-debug-o0` and point a custom launch
configuration at `build/debug-o0`.

The settings enable presets and copy `compile_commands.json` to the source root
for clangd. For the [C/C++](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cpptools)
extension, `c_cpp_properties.json` takes flags from the active CMake preset,
then from `build/host-tests` for unit tests. Files outside both builds, such as
the opt-in kernel in `rtos/`, fall back to `arm-none-eabi-gcc` with the debug
defines. Formatting is covered in [README.md](../README.md#format).

## Standalone examples

Open an example directory as its own workspace folder and select its `debug`
preset. Nested example presets stay separate from the repository root's preset
selection. Build commands and expected results: [examples/README.md](../examples/README.md).

For your own application, choose the editor settings, tasks, and debugger
configuration you need; the package requires none.
