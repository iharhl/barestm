# Examples

Minimal apps that exercise the packaged CMake targets. Treat these as the
external firmware project. Full FetchContent / submodule recipes:
[docs/consume.md](../docs/consume.md).

| Target | Example | Flash layout |
| ------ | ------- | ------------ |
| `barestm::firmware_direct` | [`direct_fw/`](direct_fw/) | Full flash @ `0x08000000`, no bootloader; with allocator |
| `barestm::firmware_direct` + `barestm::rtos_preempt` | [`rtos_preempt/`](rtos_preempt/) | Full flash @ `0x08000000`; two tasks, ISR semaphore, ceiling mutex; no allocator |
| `barestm::firmware_direct` + `barestm::drivers` | [`watchdog/`](watchdog/) | Full flash @ `0x08000000`; separate `iwdg_fw` and `wwdg_fw` periodic-work demos; no allocator |
| `barestm::startup` | [`custom_fw/`](custom_fw/) | Consumer-owned `linker.ld` which uses full flash |
| `barestm::firmware` | [`stub_fw/`](../tests/stub_fw/) | Handoff @ `0x08001000` + CRC footer |

For `barestm::firmware`, use the existing handoff image under
[`tests/stub_fw/`](../tests/stub_fw/) — it already links that target, runs
CRT self-checks, and produces `stub_fw_packaged.bin` via `append-footer`.

The examples also serve as manual validators on real hardware, so they include
small self-checks and debugger-visible results to help verify the project's
behavior.
