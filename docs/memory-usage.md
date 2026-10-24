# Memory usage (STM32C011F6)

Flash and SRAM of every in-tree image, measured at commit `21135e4` with
**arm-none-eabi-gcc 15.3.1**. Re-measure after a size-sensitive change.

Flash is loadable `.isr_vector` + `.text` + `.data`. SRAM is `.data` +
`.bss` + `.noinit` + `.heap` + the 128 B [boot data](architecture.md#boot-data).
Both match [`cmake/size_report.sh`](../cmake/size_report.sh). DWARF and
runtime stack usage are not counted.

Columns are the optimization levels: `-O0` and `-Og` are Debug
(`DEBUG_OPTIMIZATION`), `-Os` is Release with LTO. SRAM does not change
with the optimization level beyond a few bytes.

## Budgets

| Region | Size | Used by |
| --- | ---: | --- |
| Bootloader | 4096 B | `bootloader` |
| Handoff firmware | 28608 B | 28 KB slot minus the 64 B footer ([layout](architecture.md#memory-layout-stm32c011f6)) |
| Direct-reset firmware | 32768 B | `barestm::firmware_direct` |
| SRAM | 6144 B | Every image |

## Bootloader

Percentages are of the 4 KB bootloader flash. Bold entries exceed it: the
link fails with `region 'FLASH' overflowed`.

| Features | Options | `-O0` | `-Og` | `-Os` LTO | SRAM |
| --- | --- | ---: | ---: | ---: | ---: |
| Verify and jump | defaults | 2376 B (58.0%) | 1564 B (38.2%) | 1192 B (29.1%) | 256 B |
| RTT log | `BL_DEBUG_LOG=rtt` | 3932 B (96.0%) | 2480 B (60.5%) | 1944 B (47.5%) | 600 B |
| USART diagnostics | `BL_DEBUG_LOG=usart`, `CRASH_DUMP_UART_ENABLED=ON` | 3992 B (97.5%) | 2848 B (69.5%) | 2320 B (56.6%) | 320 B |
| IAP | `BL_IAP_ENABLED=ON` | **4972 B (121.4%)** | 3292 B (80.4%) | 2420 B (59.1%) | 256 B |
| IAP, UART crash report | IAP + `CRASH_DUMP_UART_ENABLED=ON` | **5924 B (144.6%)** | 4056 B (99.0%) | 3112 B (76.0%) | 320 B |
| Full, USART | IAP + USART diagnostics | **6292 B (153.6%)** | **4380 B (106.9%)** | 3436 B (83.9%) | 320 B |
| Full, RTT | IAP + `BL_DEBUG_LOG=rtt` + `CRASH_DUMP_UART_ENABLED=ON` | **7536 B (184.0%)** | **5028 B (122.8%)** | 3880 B (94.7%) | 664 B |

A bootloader with IAP builds only with optimization, and a full-featured one
only in Release. The [handoff example](../examples/handoff/) is the
"IAP, UART crash report" row; its Debug build has 40 B of headroom.

## Firmware

SRAM and the budget percentages are for the Release build.

| Image | Linkage | `-O0` | `-Og` | `-Os` LTO | SRAM | Release budget |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| [`stub_fw`](../tests/stub_fw/) | handoff | 1272 B | 908 B | 796 B | 336 B | 2.8% flash, 5.5% SRAM |
| `stub_fw`, UART crash report | handoff | 2372 B | 1748 B | 1468 B | 400 B | 5.1% flash, 6.5% SRAM |
| [`handoff_fw`](../examples/handoff/) | handoff | 2572 B | 1872 B | 1508 B | 328 B | 5.3% flash, 5.3% SRAM |
| [`direct_fw`](../examples/direct_fw/) | direct | 1044 B | 724 B | 628 B | 260 B | 1.9% flash, 4.2% SRAM |
| [`malloc_fw`](../examples/malloc/) | direct | 3640 B | 2092 B | 1688 B | 284 B | 5.2% flash, 4.6% SRAM |
| [`custom_fw`](../examples/custom_fw/) | custom | 1832 B | 1236 B | 940 B | 256 B | 2.9% flash, 4.2% SRAM |
| [`rtos_preempt_fw`](../examples/rtos_preempt/) | direct | 5284 B | 3152 B | 2396 B | 1392 B | 7.3% flash, 22.7% SRAM |
| [`iwdg_fw`](../examples/watchdog/) | direct | 1420 B | 996 B | 820 B | 268 B | 2.5% flash, 4.4% SRAM |
| [`wwdg_fw`](../examples/watchdog/) | direct | 1712 B | 1216 B | 896 B | 272 B | 2.7% flash, 4.4% SRAM |
| [`log_rtt_fw`](../examples/log_rtt/) | direct | 2712 B | 1776 B | 1484 B | 600 B | 4.5% flash, 9.8% SRAM |
| [`crc_fw`](../examples/crc/) | direct | 1568 B | 1044 B | 892 B | 264 B | 2.7% flash, 4.3% SRAM |

## Measurement

After a build, from the repo root:

```bash
cmake/size_report.sh build/release/bootloader/bootloader.elf 4096 6144 32768 128
```

To measure a configuration that overflows, configure it with
`-DCMAKE_EXE_LINKER_FLAGS=-Wl,--noinhibit-exec` so the linker
still writes the ELF.
