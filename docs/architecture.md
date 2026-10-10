# Architecture

Bare-metal STM32 package: a **core** (CRT, crash dump, allocator) plus a
**device pack** (register map, layout, vector table, linker MEMORY) plus
C0 low-layer drivers. Only STM32C011xx is implemented today.

```mermaid
flowchart TB
  app[Consumer main.c]
  subgraph pkg [This package]
    core[core CRT crash dump malloc]
    rtos[rtos optional preempt]
    device[device/stm32c011xx]
    drivers[drivers USART RCC FLASH CRC]
    bl[bootloader opt-in]
  end
  app --> core
  app --> rtos
  core --> device
  rtos --> core
  rtos --> device
  drivers --> device
  bl --> core
  bl --> drivers
```

## Layers

| Directory | Role |
| --------- | ---- |
| `core/` | `isr_reset`, `.data`/`.bss` init, crash dump, malloc, shared `sections.ld`, CPU/IRQ helpers ([consume.md](consume.md#core-helpers)) |
| `rtos/` | Optional preemptive kernel (`barestm::rtos_preempt`). Not linked by default |
| `device/<part>/` | Register map, `layout.h`, IRQ table, MEMORY maps, CPU flags, J-Link name |
| `drivers/` | C0 LL (USART, RCC, FLASH, CRC). Not a portable HAL |
| `bootloader/` | Verify, jump, optional UART IAP |

CMake selects the pack with `STM32_DEVICE` (default `stm32c011xx`) and
includes `device/${STM32_DEVICE}/device.cmake`. Follow-ups when a second
part lands: [porting.md](porting.md#when-adding-another-mcu).

## Product modes

```mermaid
flowchart LR
  subgraph direct [Direct reset]
    D1["barestm::firmware_direct"] --> Flash0["0x08000000 full flash"]
  end
  subgraph handoff [Bootloader handoff]
    BL["bootloader"] --> FlashBL["0x08000000 4 KB"]
    FW["barestm::firmware"] --> FlashFW["0x08001000 plus CRC footer"]
  end
```

Direct-reset images own the vector table at `0x08000000`. Handoff images sit
after the bootloader; `fw_jump()` remaps `SCB_VTOR` before entering firmware.

## Memory layout (STM32C011F6)

```
Flash (32 KB):
  0x08000000  +-------------------------+
              | Bootloader (4 KB)       |
  0x08000FFF  |                         |
  0x08001000  +-------------------------+
              | Firmware vector table   |  <- FW_BASE (SCB_VTOR)
              | & code (.text, .rodata) |
              | & padding (0xFF)        |
  0x08007FBF  | (up to 28 KB - 64 B)    |
  0x08007FC0  +-------------------------+
              | fw_footer_t (64 B)      |  <- FW_FOOTER_BASE
  0x08007FFF  +-------------------------+

SRAM (6 KB):
  0x20000000  +-----------------------+
              | crash_dump_t (128 B)  |  never re-initialised by CRT
  0x20000080  +-----------------------+
              | .data / .bss / .noinit|
              | heap (if malloc) /    |
              | stack                 |
  0x20001800  +-----------------------+
```

Every MEMORY map that defines RAM starts at `0x20000080` so `.data`/`.bss`
never touch the dump. Bootloader, handoff, and direct-reset MEMORY maps
live in the device pack (`linker/bootloader.ld`, `handoff.ld`,
`direct.ld`). Constants: [device/stm32c011xx/layout.h](../device/stm32c011xx/layout.h)
and [tools/layout.py](../tools/layout.py). Allocator: [malloc.md](malloc.md).

Direct-reset (`barestm::firmware_direct`) uses the full 32 KB at `0x08000000`
and has no footer hole.

## Image sizes (STM32C011F6)

Snapshot of in-tree binaries, **arm-none-eabi-gcc 15.3.1**, 2026-09-04.
Flash is loadable `.isr_vector` + `.text` + `.data` (same as
[`cmake/size_report.sh`](../cmake/size_report.sh)). SRAM is `.data` +
`.bss` + `.noinit` + `.heap` + the 128 B crash-dump reserve. DWARF is not
counted. Re-measure after a size-sensitive change.

| Image | Build | Flash | SRAM | Budget |
| ----- | ----- | ----: | ---: | ------ |
| Bootloader, debug diagnostics | `-Og`, `CRASH_DUMP_UART_ENABLED=ON`, `BL_DEBUG_LOG=usart` | 2600 B | 128 B | 63.5% of 4 KB flash |
| Bootloader | `-Os` (release, no extras) | 1240 B | 128 B | 30.3% of 4 KB flash |
| Bootloader, UART update | `-Os`, `BL_IAP_ENABLED=ON` | 2672 B | 128 B | 65.2% of 4 KB flash |
| Firmware + malloc | `-Os`, [`example/malloc`](../example/malloc/) (`barestm::firmware_direct` + `barestm::malloc`) | 1716 B | 144 B | 5.2% of 32 KB flash, 2.3% of 6 KB SRAM |
| Firmware + RTOS | `-Os`, [`example/rtos_preempt`](../example/rtos_preempt/) (`barestm::firmware_direct` + `barestm::rtos_preempt`) | 2924 B | 1460 B | 8.9% of 32 KB flash, 23.8% of 6 KB SRAM |
| Firmware + log | `-Os`, [`example/custom_fw`](../example/custom_fw/) (`barestm::log_usart` + `LOG_*` output) | 1040 B | 128 B | 3.2% of 32 KB flash, 2.1% of 6 KB SRAM |

Bootloader SRAM without RTT is only the dump: no `.bss`. Malloc SRAM is dump plus a
few bytes of example `.bss`; the heap is the leftover RAM at runtime
(see [malloc.md](malloc.md)) and is **not** a sized ELF section here.
RTOS SRAM includes the 256 B idle stack, two 384 B example task stacks,
TCBs, and kernel queues.

Refresh (from the repo root, after the matching configure/build):

```bash
cmake/size_report.sh build/release/bootloader/bootloader.elf \
    4096 6144 32768 128
```

## Reset and handoff

1. Hardware reset loads MSP and `isr_reset` from the table at `0x08000000`
   (bootloader or a direct-reset image).
2. `isr_reset` masks IRQs, optionally brings up USART1, copies `.data`,
   clears `.bss`, unmasks IRQs, calls `main()`.
3. Bootloader `main` verifies the footer at `FW_FOOTER_BASE`. On success,
   `fw_jump()` clears NVIC, sets `SCB_VTOR = FW_BASE`, and branches to the
   firmware reset handler.
4. Firmware `isr_reset` runs the same CRT against the handoff MEMORY map.

IAP and diagnostics: [iap.md](iap.md).

## Optional preemptive kernel

`barestm::rtos_preempt` is an opt-in static-task kernel (MSP for kernel/ISRs,
PSP for tasks, PendSV switch, 1 ms SysTick). Firmware that does not link it
keeps the weak `isr_pendsv` / `isr_systick` halt aliases. It cannot share an
image with `barestm::malloc`. Details: [rtos.md](rtos.md).

## Vector table

Core exception aliases (`isr_svcall`, `isr_pendsv`, `isr_systick`) live
in [core/startup.c](../core/startup.c). Weak `isr_hardfault` / `isr_nmi`
are the crash-dump trampoline in
[core/crash_dump_entry.c](../core/crash_dump_entry.c). The device IRQ table is
[device/stm32c011xx/vectors.c](../device/stm32c011xx/vectors.c).
IVT size and 128-byte VTOR alignment are asserted in
[device/stm32c011xx/linker/ivt.ld](../device/stm32c011xx/linker/ivt.ld).

## RTT logging

RTT channel 0 has one up/down descriptor. The default Cortex-M0+ storage
is 344 bytes: a 72-byte control block, 256-byte output buffer, and 16-byte
input buffer. `RTT_BUFFER_SIZE` configures the output buffer; the
ring reserves one byte to distinguish full from empty.

The control block lives in BSS and initializes lazily on the first write
after C runtime initialization. Bootloader and firmware reuse SRAM, so
unread bootloader logs can be overwritten during handoff; reset can also
clear them. No persistent logging region is reserved.

Setup and write semantics: [RTT logging usage](consume.md#rtt-logging).

RTT measurements, **arm-none-eabi-gcc 15.3.1**, 2026-09-10, with
`RTT_BUFFER_SIZE=256` and UART crash output disabled:

| Image | Build | Flash | SRAM | Budget |
| ----- | ----- | ----: | ---: | ------ |
| Bootloader, RTT | `arm-gcc-debug-diag-rtt` (`-Og`) | 2328 B | 472 B | 56.8% of 4 KB flash |
| Bootloader, RTT | `arm-gcc-release-diag-rtt` (`-Os`) | 2104 B | 472 B | 51.4% of 4 KB flash |

The totals include the 128-byte crash reserve but exclude runtime stack
usage.
