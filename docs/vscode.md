# VS Code tooling guide

Local how-to for driving this repo from the VSCode editor. Presets in
`CMakePresets.json` are the source of truth; CMake Tools is primary for
day-to-day configure/build/test; Tasks are thin helpers (preset picker,
flash/erase, debug `preLaunchTask`).

Requires: [CMake Tools](https://marketplace.visualstudio.com/items?itemName=ms-vscode.cmake-tools), `arm-none-eabi-gcc`, Ninja, CMake 3.20+, `uv` (packaging +
integration tests). On-target debug also needs
[Cortex-Debug](https://marketplace.visualstudio.com/items?itemName=marus25.cortex-debug)
and a J-Link.

One-time: `uv sync` at the repo root.

---

## Mental model

| Layer | Use for |
| --- | --- |
| **CMake Tools** | Pick configure preset, Build, Build Target, Test, Run Workflow |
| **Tasks** (`Run Task`) | Preset picker builds, flash/erase/cppcheck/size, host tests, Test All |
| **Run and Debug** | J-Link bootloader / stub_fw (Cortex-Debug) |
| **CLI** | Same preset names (`cmake --preset ...`, `cmake --workflow ...`) |

Build trees:

| Preset | Output dir |
| --- | --- |
| `arm-gcc-debug` | `build/debug/` |
| `arm-gcc-debug-o0` | `build/debug-o0/` |
| `arm-gcc-debug-diag` | `build/debug-diag/` |
| `arm-gcc-debug-diag-rtt` | `build/debug-diag-rtt/` |
| `arm-gcc-release` | `build/release/` |
| `arm-gcc-release-diag` | `build/release-diag/` |
| `arm-gcc-release-diag-rtt` | `build/release-diag-rtt/` |
| `arm-gcc-release-iap` | `build/release-iap/` |
| `host-tests` | `build/host-tests/` |

On-target debug launch configs always use `build/debug/`.

---

## CMake Tools

Command Palette entries (names may vary slightly by CMake Tools version):

1. **CMake: Select Configure Preset** - choose one of the presets above.
2. **CMake: Configure** - write the build tree for the active preset.
3. **CMake: Build** - build the default / all targets for that tree.
4. **CMake: Build Target** - build one target (see tables below).
5. **CMake: Run Tests** - run tests for the active preset (ARM: integration
   py tests; host-tests: Unity unit tests).
6. **CMake: Run Workflow** - chained configure -> build -> test.

### Configure presets

| Preset | Meaning |
| --- | --- |
| ARM GCC Debug (-Og) | Default on-target debug (`DEBUG`, `-Og`) |
| ARM GCC Debug (-O0) | Debug with full line stepping |
| ARM GCC Debug + diagnostics | Debug + USART crash dump + bootloader USART log |
| ARM GCC Debug + RTT diagnostics | Debug + bootloader SEGGER RTT log; UART crash output off |
| ARM GCC Release | Size-optimized (`-Os -DRELEASE`) |
| ARM GCC Release + diagnostics | Release + diagnostics |
| ARM GCC Release + RTT diagnostics | Release + bootloader SEGGER RTT log; UART crash output off |
| ARM GCC Release + IAP | Release + `BL_IAP_ENABLE` |
| Host Unit Tests | Host Unity runners (no ARM toolchain) |

### Workflow presets (**CMake: Run Workflow**)

| Workflow | Steps |
| --- | --- |
| `arm-debug` | configure + build + test `arm-gcc-debug` |
| `arm-debug-diag` | configure + build `arm-gcc-debug-diag` (no test) |
| `arm-release` | configure + build + test `arm-gcc-release` |
| `host-tests` | configure + build + test `host-tests` |

### Build targets

Use **CMake: Build Target** after selecting an ARM configure preset.

| Target | What it does |
| --- | --- |
| `bootloader` | Bootloader ELF + `.hex` / `.bin` / padded `_packaged.{bin,hex}` + size report |
| `stub_fw` | Stub firmware + CRC-packaged `_packaged.{bin,hex}` (`append-footer`) |
| `direct_fw` | Example: full-flash image (`barestm::firmware_direct`) |
| `custom_fw` | Example: custom linker + `barestm::startup` |
| `rtos_preempt_fw` | Example: preemptive kernel (`barestm::rtos_preempt`) |
| `cppcheck` | Project cppcheck custom target |
| `size` | `arm-none-eabi-size` on bootloader + stub_fw |
| `flash_bootloader` | J-Link: bootloader @ `0x08000000` |
| `flash_fw` | J-Link: `stub_fw_packaged.bin` @ `0x08001000` |
| `flash_all` | Both flash targets |
| `erase` | J-Link mass erase |
| `rtt` | J-Link RTT logger: RTT channel 0 -> `build/<preset>/rtt.log` |

Flash/erase targets appear only when `JLinkExe` is on `PATH`. The `rtt`
target appears only when `JLinkRTTLogger` is on `PATH`.

### Host Unit Tests preset

Select **Host Unit Tests**, then Build / Run Tests. Executables written to:
`build/host-tests/<test-name>`

NOTE: Do not use an ARM preset; switch to `host-tests`.

---

## Tasks (Run Task)

Open: Command Palette -> **Tasks: Run Task**.

Default build (`Cmd/Ctrl+Shift+B`) runs **ARM: Build** and prompts
for a preset.

| Task | Prompts | Effect |
| --- | --- | --- |
| **ARM: Build** | ARM preset (8 options) | `cmake --preset ... && cmake --build --preset ...` |
| **ARM: Build (debug)** | - | Fixed `arm-gcc-debug` (standard Cortex-Debug preLaunch) |
| **ARM: Build (debug RTT)** | - | Fixed `arm-gcc-debug-diag-rtt` (RTT Cortex-Debug preLaunch) |
| **ARM: Test** | debug or release | Configure + build + integration tests for that preset |
| **ARM: Cppcheck** | - | Builds debug, then runs `cppcheck` |
| **ARM: Size report** | - | Builds debug, then runs size report |
| **ARM: Flash all (J-Link)** | - | Builds debug, then `--target flash_all` |
| **ARM: Flash bootloader (J-Link)** | - | Builds debug, then `--target flash_bootloader` |
| **ARM: Erase (J-Link)** | - | `--target erase` on debug tree (no rebuild) |
| **Host: Build (unit tests)** | - | Root `host-tests` configure + build |
| **Host: Test (unit)** | - | Builds host tests, then `ctest --preset host-tests` |
| **Format: clang-format** | - | Formats of all the project's `.c`/`.h` files |
| **Test All (ARM + Host)** | ARM test preset | Runs **ARM: Test** and **Host: Test (unit)** in parallel (default test task) |

There is no Task for every preset or for `direct_fw` / `custom_fw` /
`rtos_preempt_fw`. Use **ARM: Build** (picker) or CMake Tools **Build
Target**.

---

## Run and Debug

Panel: Run and Debug -> pick a configuration -> Start. Needs Cortex-Debug
and a J-Link. Reset always enters the bootloader at `0x08000000`; stub
`main` runs only after verify + jump.

| Configuration | Programs | Stops at | Symbols |
| --- | --- | --- | --- |
| **Debug stub_fw via bootloader (J-Link)** | both `_packaged.hex` | stub `main` | both ELFs |
| **Debug bootloader (J-Link)** | bootloader `_packaged.hex` only | bootloader `main` | both ELFs |
| **Attach (J-Link)** | nothing (no reset) | wherever the core is | both ELFs |

To step with `-O0`, build **arm-gcc-debug-o0** via Tasks/CMake Tools, then
point a custom launch config at `build/debug-o0/...` (stock configs stay on
`build/debug/`).

---

## Cheat sheet

| Goal | Fastest UI path |
| --- | --- |
| Default ARM debug build | Task **ARM: Build** -> `arm-gcc-debug`, or CMake Tools + that preset + Build |
| Release / o0 / diag build | Task **ARM: Build** -> pick preset, or Select Configure Preset + Build |
| Build only stub_fw / examples | CMake Tools -> ARM preset -> **Build Target** -> `stub_fw` / `direct_fw` / `custom_fw` / `rtos_preempt_fw` |
| Integration tests | Task **ARM: Test**, or workflow `arm-debug` / `arm-release`, or CMake Test on ARM preset |
| Host unit tests | Task **Host: Test (unit)**, or preset Host Unit Tests + Test, or workflow `host-tests` |
| Everything testable | Task **Test All (ARM + Host)** |
| Flash bootloader + stub | Task **ARM: Flash all (J-Link)** (or Build Target `flash_all`) |
| Flash bootloader only | Task **ARM: Flash bootloader (J-Link)** (or Build Target `flash_bootloader`) |
| Flash firmware only | CMake Tools -> **Build Target** -> `flash_fw` |
| Erase chip | Task **ARM: Erase (J-Link)** |
| Size / cppcheck | Matching ARM Tasks (debug tree) or Build Target |
| Format C files | Task **Format: clang-format** |
| Debug stub firmware | Run and Debug -> **Debug stub_fw via bootloader (J-Link)** |
| Debug bootloader | Run and Debug -> **Debug bootloader (J-Link)** |
| Inspect a running chip | Run and Debug -> **Attach (J-Link)** |
| Diag UART image | Preset `arm-gcc-debug-diag` or `arm-gcc-release-diag`, then Build |
| IAP-enabled image | Preset `arm-gcc-release-iap`, then Build |

---

## CLI equivalents

```bash
# ARM
cmake --preset arm-gcc-debug && cmake --build --preset arm-gcc-debug
cmake --build --preset arm-gcc-debug --target stub_fw   # or direct_fw, flash_all, ...
ctest --preset arm-gcc-debug --output-on-failure
cmake --workflow arm-debug

# Host
cmake --preset host-tests && cmake --build --preset host-tests
ctest --preset host-tests --output-on-failure
cmake --workflow host-tests
```

---

## Notes

- Switching between ARM and `host-tests` in CMake Tools changes the whole
  configure graph (toolchain vs host). That is expected; pick the preset that
  matches what you are building.
- Tasks that flash/size/cppcheck always drive the **debug** tree so paths match
  launch.json and the usual flash layout.
- Settings already force presets (`cmake.useCMakePresets: always`) and copy
  `compile_commands.json` to the source root for clangd. C formatting lives in
  [`.clang-format`](../.clang-format); see the root [README](../README.md#format).
