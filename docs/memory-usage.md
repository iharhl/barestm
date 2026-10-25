# Memory usage (STM32C011F6)

Flash and SRAM of every in-tree image, measured with
**arm-none-eabi-gcc 15.3.1** when this file last changed. Re-measure after a size-sensitive change.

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
| Verify and jump | defaults | 2352 B (57.4%) | 1576 B (38.5%) | 1136 B (27.7%) | 256 B |
| RTT log | `BL_DEBUG_LOG=rtt` | 3908 B (95.4%) | 2492 B (60.8%) | 1892 B (46.2%) | 600 B |
| USART diagnostics | `BL_DEBUG_LOG=usart`, `CRASH_DUMP_UART_ENABLED=ON` | 3764 B (91.9%) | 2656 B (64.8%) | 2092 B (51.1%) | 320 B |
| IAP | `BL_IAP_ENABLED=ON` | **4948 B (120.8%)** | 3304 B (80.7%) | 2364 B (57.7%) | 256 B |
| IAP, UART crash report | IAP + `CRASH_DUMP_UART_ENABLED=ON` | **5696 B (139.1%)** | 3864 B (94.3%) | 2900 B (70.8%) | 320 B |
| Full, USART | IAP + USART diagnostics | **6064 B (148.0%)** | **4188 B (102.2%)** | 3212 B (78.4%) | 320 B |
| Full, RTT | IAP + `BL_DEBUG_LOG=rtt` + `CRASH_DUMP_UART_ENABLED=ON` | **7308 B (178.4%)** | **4836 B (118.1%)** | 3672 B (89.6%) | 664 B |

A bootloader with IAP builds only with optimization, and a full-featured one
only in Release. The [handoff example](../examples/handoff/) is the
"IAP, UART crash report" row; its Debug build has 232 B of headroom.

## Firmware

SRAM and the budget percentages are for the Release build.

| Image | Linkage | `-O0` | `-Og` | `-Os` LTO | SRAM | Release budget |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| [`stub_fw`](../tests/stub_fw/) | handoff | 1208 B | 888 B | 776 B | 336 B | 2.7% flash, 5.5% SRAM |
| `stub_fw`, UART crash report | handoff | 2104 B | 1524 B | 1296 B | 400 B | 4.5% flash, 6.5% SRAM |
| [`handoff_fw`](../examples/handoff/) | handoff | 2304 B | 1648 B | 1336 B | 328 B | 4.7% flash, 5.3% SRAM |
| [`direct_fw`](../examples/direct_fw/) | direct | 980 B | 704 B | 608 B | 260 B | 1.9% flash, 4.2% SRAM |
| [`malloc_fw`](../examples/malloc/) | direct | 3576 B | 2072 B | 1668 B | 284 B | 5.1% flash, 4.6% SRAM |
| [`custom_fw`](../examples/custom_fw/) | custom | 1768 B | 1216 B | 920 B | 256 B | 2.8% flash, 4.2% SRAM |
| [`rtos_preempt_fw`](../examples/rtos_preempt/) | direct | 5144 B | 3112 B | 2348 B | 1392 B | 7.2% flash, 22.7% SRAM |
| [`iwdg_fw`](../examples/watchdog/) | direct | 1356 B | 976 B | 800 B | 268 B | 2.4% flash, 4.4% SRAM |
| [`wwdg_fw`](../examples/watchdog/) | direct | 1648 B | 1196 B | 876 B | 272 B | 2.7% flash, 4.4% SRAM |
| [`log_rtt_fw`](../examples/log_rtt/) | direct | 2648 B | 1756 B | 1464 B | 600 B | 4.5% flash, 9.8% SRAM |
| [`crc_fw`](../examples/crc/) | direct | 1580 B | 1088 B | 932 B | 264 B | 2.8% flash, 4.3% SRAM |

## Measurement

After a build, from the repo root:

```bash
cmake/size_report.sh build/release/bootloader/bootloader.elf 4096 6144 32768 128
```

To measure a configuration that overflows, configure it with
`-DCMAKE_EXE_LINKER_FLAGS=-Wl,--noinhibit-exec` so the linker
still writes the ELF.
