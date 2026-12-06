# Footprint and performance

Flash, SRAM and timing of the in-tree images and modules, measured on
**STM32C011F6** (Cortex-M0+, 12 MHz HSI, 0 flash wait states) with
**arm-none-eabi-gcc 15.3.1** when this file last changed. Re-measure after a
size- or timing-sensitive change.

Columns are the optimization levels: `-O0` and `-Og` are Debug
(`DEBUG_OPTIMIZATION`), `-Os` is Release with LTO.

## Memory

Flash is loadable `.isr_vector` + `.text` + `.data`. SRAM is `.data` +
`.bss` + `.noinit` + `.heap` + the 128 B [boot data](boot.md#boot-data).
Both match [`cmake/size_report.sh`](../cmake/size_report.sh). DWARF and
runtime stack usage are not counted. SRAM does not change with the
optimization level beyond a few bytes.

### Budgets

| Region | Size | Used by |
| --- | ---: | --- |
| Bootloader | 4096 B | `bootloader` |
| Handoff firmware | 28608 B | 28 KB slot minus the 64 B footer ([layout](../README.md#memory-layout)) |
| Direct-reset firmware | 32768 B | `barestm::firmware_direct` |
| SRAM | 6144 B | Every image |

### Bootloader

Percentages are of the 4 KB bootloader flash. Bold entries exceed it: the
link fails with `region 'FLASH' overflowed`.

| Features | Options | `-O0` | `-Og` | `-Os` LTO | SRAM |
| --- | --- | ---: | ---: | ---: | ---: |
| Verify and jump | defaults | 2396 B (58.5%) | 1584 B (38.7%) | 1136 B (27.7%) | 256 B |
| RTT log | `BL_DEBUG_LOG=rtt` | 3952 B (96.5%) | 2500 B (61.0%) | 1892 B (46.2%) | 600 B |
| USART diagnostics | `BL_DEBUG_LOG=usart`, `CRASH_DUMP_UART_ENABLED=ON` | 3928 B (95.9%) | 2668 B (65.1%) | 2100 B (51.3%) | 320 B |
| IAP | `BL_IAP_ENABLED=ON` | **5188 B (126.7%)** | 3328 B (81.2%) | 2376 B (58.0%) | 256 B |
| IAP, UART crash report | IAP + `CRASH_DUMP_UART_ENABLED=ON` | **6048 B (147.7%)** | 3900 B (95.2%) | 2916 B (71.2%) | 320 B |
| Full, USART | IAP + USART diagnostics | **6416 B (156.6%)** | **4224 B (103.1%)** | 3228 B (78.8%) | 320 B |
| Full, RTT | IAP + `BL_DEBUG_LOG=rtt` + `CRASH_DUMP_UART_ENABLED=ON` | **7660 B (187.0%)** | **4872 B (118.9%)** | 3692 B (90.1%) | 664 B |

A bootloader with IAP builds only with optimization, and a full-featured one
only in Release.

### Firmware

SRAM and the budget percentages are for the Release build.

| Image | Linkage | `-O0` | `-Og` | `-Os` LTO | SRAM | Release budget |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| [`stub_fw`](../tests/stub_fw/) | handoff | 1232 B | 896 B | 776 B | 336 B | 2.7% flash, 5.5% SRAM |
| `stub_fw`, UART crash report | handoff | 2248 B | 1536 B | 1304 B | 400 B | 4.6% flash, 6.5% SRAM |
| [`handoff_fw`](../examples/handoff/) | handoff | 2448 B | 1660 B | 1344 B | 328 B | 4.7% flash, 5.3% SRAM |
| [`direct_fw`](../examples/direct_fw/) | direct | 1004 B | 712 B | 608 B | 260 B | 1.9% flash, 4.2% SRAM |
| [`malloc_fw`](../examples/malloc/) | direct | 3700 B | 2040 B | 1700 B | 284 B | 5.2% flash, 4.6% SRAM |
| [`custom_fw`](../examples/custom_fw/) | custom | 1832 B | 1220 B | 920 B | 256 B | 2.8% flash, 4.2% SRAM |
| [`rtos_preempt_fw`](../examples/rtos_preempt/) | direct | 5924 B | 3444 B | 2484 B | 1444 B | 7.6% flash, 23.5% SRAM |
| [`iwdg_fw`](../examples/watchdog/) | direct | 1412 B | 988 B | 800 B | 268 B | 2.4% flash, 4.4% SRAM |
| [`wwdg_fw`](../examples/watchdog/) | direct | 1700 B | 1192 B | 884 B | 272 B | 2.7% flash, 4.4% SRAM |
| [`log_rtt_fw`](../examples/log_rtt/) | direct | 2672 B | 1764 B | 1464 B | 600 B | 4.5% flash, 9.8% SRAM |
| [`crc_fw`](../examples/crc/) | direct | 1604 B | 1096 B | 932 B | 264 B | 2.8% flash, 4.3% SRAM |

SRAM numbers here do not show the main stack allocation (MSP reserve)
`[_eheap, _estack)`, `STACK_SIZE` bytes (256 B by default). The
`rtos_preempt_fw` figure does include its task and idle stacks
(2 * 384 B + 128 B), so its total with the main stack is 1700 B.

### RTOS kernel

Kernel flash is the image minus an empty `barestm::firmware_direct` image
(`main` in a WFI loop). The probes have one or two trivial tasks, so a few
bytes of application code are included.

| Configuration | `-Og` | `-Os` LTO |
| --- | ---: | ---: |
| Tasks, delay, yield | 1360 B | 924 B |
| Tasks + semaphores and mutexes | 1932 B | 1272 B |
| Tasks + task watchdog (`RTOS_WDG_ENABLED`) | 1532 B | 1068 B |

| Kernel SRAM | Size |
| --- | --- |
| Scheduler state | 79 B (ready FIFOs 64 B, bitmap, current, table, tick count) |
| Idle task | 36 B TCB + 128 B stack |
| Per task | 36 B TCB (44 B with the task watchdog), 28 B `rtos_task_config_t` entry in flash, and its own stack of at least 72 B (64 B saved context + 4 B guard + alignment) |

### Measuring

After a build, from the repo root:

```bash
cmake/size_report.sh build/release/bootloader/bootloader.elf 4096 6144 32768 128
```

To measure a configuration that overflows, configure it with
`-DCMAKE_EXE_LINKER_FLAGS=-Wl,--noinhibit-exec` so the linker
still writes the ELF.

## Performance

### Method

The M0+ has no DWT cycle counter, so TIM3 runs at the core clock (prescaler
0, one count per cycle). The 4–5 cycles of a back-to-back timer read are
subtracted. Each metric is 1000 samples; the table gives the minimum and the
median. They match because the paths are deterministic. Maxima are about 190
cycles higher when a SysTick lands inside a sample. Times are measured from
the API call in one context to the first instruction of the next, so they
include the exception entry and exit (~15 cycles each on M0+), the scheduler
and the context save and restore.

The probes were scratch builds outside the repository, run on 2026-11-13 over
SWD with a SEGGER J-Link.

### RTOS kernel timing

Cycles at 12 MHz; 12 cycles = 1 µs.

| Path | `-Og` | `-Os` LTO |
| --- | ---: | ---: |
| `rtos_yield()` to the next task of equal priority | 412 | 354 |
| `rtos_sem_give()` to a more urgent waiter running | 479 | 393 |
| `rtos_sem_take()` blocks, to the next task running | 417 | 340 |
| Software IRQ with `rtos_sem_give()` to waiting task | 484 | 380 |
| `rtos_sem_give()`, no waiter | 99 | 79 |
| `rtos_sem_take(…, 0)`, count available | 77 | 61 |
| `rtos_mutex_lock()` + `rtos_mutex_unlock()`, uncontended | 316 | 279 |
| SysTick with 5 tasks, nothing due (grows with task count) | 199 | 208 |

Tick-aligned `rtos_delay(n)` wakes within 3 µs of n ms, and an ISR give
reaches its task in at most 41 µs.

### Comparison with other kernels

No independent FreeRTOS or PX5 figures exist for this part. The values below
are the vendors' published numbers, measured on other cores, compilers and
configurations, and are not comparable one to one.

| | `rtos_preempt` | FreeRTOS (published) | PX5 (vendor claims) |
| --- | --- | --- | --- |
| Kernel flash | 0.9–1.3 KB | 5–10 KB ROM, configuration dependent [1] | "as little as 1 KB" [3] |
| Kernel RAM | 79 B + 164 B idle task | 236 B scheduler, four priorities (ARM7 IAR port) [1] | "1 KB of RAM" [3] |
| Per-task RAM | 36 B TCB + own stack (≥ 72 B) | 64 B incl. a 4-character name, plus the stack (ARM7 IAR port) [1] | Not stated |
| Context switch | 340–393 cycles, API call to next task | 84 cycles on Cortex-M3 (Keil), switch only, without interrupt entry [1]; ~440 cycles notify-to-wake reported on the forum [2] | "< 1 µs" at 80 MHz on "typical 32-bit MCUs" [3] |

Reading the table:

- The kernel is several times smaller in flash than a typical FreeRTOS
  build, because it has no dynamic creation, timers or heap.
- The FreeRTOS 84-cycle figure is the PendSV handler alone on a Cortex-M3,
  which has CLZ and `stmdb`/`ldmia` for r4–r11. The Cortex-M0+ needs extra
  moves for r8–r11 and a software priority search. The full API-to-task path
  measured here is closer in kind to the ~440 cycle notify-to-wake report.
- PX5's sub-µs claim means fewer than 80 cycles at 80 MHz on an unnamed core,
  and no absolute figures of its benchmark are public.

Sources: [1] [FreeRTOS FAQ: memory usage, boot times and context switch times](https://www.freertos.org/Why-FreeRTOS/FAQs/Memory-usage-boot-times-context/);
[2] [FreeRTOS forum: task switching timings](https://forums.freertos.org/t/task-switching-timings/7201);
[3] [PX5 RTOS product page](https://px5rtos.com/px5-rtos-embedded/);
