# Examples

Minimal apps that exercise the packaged CMake targets. Treat these as the
external firmware project. Full FetchContent / submodule recipes:
[docs/consume.md](../docs/consume.md).

| Target | Example | Flash layout |
| ------ | ------- | ------------ |
| `stm32::firmware_direct` | [`direct_fw/`](direct_fw/) | Full flash @ `0x08000000`, no bootloader; with allocator |
| `stm32::startup` | [`custom_fw/`](custom_fw/) | Consumer-owned `linker.ld` which uses full flash |
| `stm32::firmware` | [`stub_fw/`](../tests/stub_fw/) | Handoff @ `0x08001000` + CRC footer |

For `stm32::firmware`, use the existing handoff image under
[`tests/stub_fw/`](../tests/stub_fw/) — it already links that target, runs
CRT self-checks, and produces `stub_fw_packaged.bin` via `append-footer`.
