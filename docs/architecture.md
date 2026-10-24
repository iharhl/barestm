# Architecture

Bare-metal STM32 package: a **core** (CRT, boot data, crash dump) plus an
**arch layer** (CPU-core helpers, entry asm) plus a **device pack**
(register map, layout, vector table, linker MEMORY) plus low-layer drivers
and opt-in targets. Only STM32C011xx is implemented today.

```mermaid
flowchart TB
  app[Consumer main.c]
  subgraph pkg [This package]
    bl[bootloader opt-in]
    services[opt-in targets: malloc, log_usart, log_rtt, rtos_preempt]
    core[core: CRT, boot data, crash dump]
    drivers[drivers: USART RCC FLASH CRC IWDG WWDG]
    device[device/stm32c011xx]
    arch[device/arch/armv6m: CPU helpers, entry asm]
  end
  app --> services
  app --> core
  app --> drivers
  bl --> services
  bl --> core
  bl --> drivers
  services --> core
  services --> drivers
  core --> drivers
  core --> device
  drivers --> device
  core --> arch
  device --> arch
  arch -.-> core
  arch -.-> device
```

Dashed edges: [`exc_entry.S`](../device/arch/armv6m/exc_entry.S) takes the
crash-record offsets from `crash_dump.h` and `BOOTDATA_BASE` from `layout.h`.

## Layers

| Directory | Role |
| --------- | ---- |
| `core/` | `isr_reset`, `.data`/`.bss` init, boot data, crash dump, shared `sections.ld` |
| `services/` | Opt-in allocator (`malloc/`) and `LOG_*` logging with USART or RTT backends (`log/`) |
| `rtos/` | Optional preemptive kernel (`barestm::rtos_preempt`). Not linked by default |
| `device/<part>/` | Register map, `layout.h`, IRQ table, MEMORY maps, CPU flags, J-Link name |
| `device/arch/<arch>/` | CPU-core layer included by the pack's `device.cmake`: `cpu.h` / `interrupts.h` helpers ([consume.md](consume.md#core-helpers)), `exc_isr.h`, and the exception and image entry `.S` files. |
| `drivers/` | LL (USART, RCC, FLASH, CRC, IWDG, WWDG). Not a portable HAL |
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
    FW["barestm::firmware_handoff"] --> FlashFW["0x08001000 plus CRC footer"]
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
              | bootdata_t (128 B)    |  never re-initialised by CRT
  0x20000080  +-----------------------+
              | .data / .bss / .noinit|
              | heap (if malloc) /    |
              | stack                 |
  0x20001800  +-----------------------+
```

Every MEMORY map that defines RAM starts at `0x20000080` so `.data`/`.bss`
never touch the boot data. Bootloader, handoff, and direct-reset MEMORY maps
live in the device pack (`linker/bootloader.ld`, `handoff.ld`,
`direct.ld`). Constants: [device/stm32c011xx/layout.h](../device/stm32c011xx/layout.h)
and [tools/layout.py](../tools/layout.py). Allocator: [malloc.md](malloc.md).

Direct-reset (`barestm::firmware_direct`) uses the full 32 KB at `0x08000000`
and has no footer hole.

## Boot data

The first 128 B of SRAM hold `bootdata_t`
([core/bootdata.h](../core/bootdata.h)). The C runtime never initializes
it, so one image can pass information to the next across a reset or the
bootloader handoff:

| Field | Written by | Read by |
| --- | --- | --- |
| `crash` (`crash_dump_t`, 120 B) | [Crash capture](#crash-capture) | Bootloader report (then cleared), debugger |
| `iap_request` | `bootdata_iap_enter()` | Bootloader, via `bootdata_iap_consume()` (read and clear) |
| `reset_cause` | `isr_reset` of the first image after a hardware reset | `bootdata_reset_cause()` |

A power-on reset invalidates the crash record and IAP request, because SRAM
content is then undefined. Bootloader and firmware must use the same layout.

## Image sizes (STM32C011F6)

Snapshot of in-tree binaries, **arm-none-eabi-gcc 15.3.1**, 2026-10-24.
Flash is loadable `.isr_vector` + `.text` + `.data` (same as
[`cmake/size_report.sh`](../cmake/size_report.sh)). SRAM is `.data` +
`.bss` + `.noinit` + `.heap` + the 128 B boot-data region. DWARF is not
counted. Re-measure after a size-sensitive change.

| Image | Build | Flash | SRAM | Budget |
| ----- | ----- | ----: | ---: | ------ |
| Bootloader, debug diagnostics | `-Og`, `CRASH_DUMP_UART_ENABLED=ON`, `BL_DEBUG_LOG=usart` | 2848 B | 320 B | 69.5% of 4 KB flash |
| Bootloader, debug RTT | `-Og`, `BL_DEBUG_LOG=rtt` (`arm-gcc-debug-diag-rtt`) | 2480 B | 600 B | 60.5% of 4 KB flash |
| Bootloader, release RTT | `-Os`, LTO, `BL_DEBUG_LOG=rtt` (`arm-gcc-release-diag-rtt`) | 1944 B | 600 B | 47.5% of 4 KB flash |
| Bootloader | `-Os`, LTO (release, no extras) | 1192 B | 256 B | 29.1% of 4 KB flash |
| Bootloader, UART update | `-Os`, LTO, `BL_IAP_ENABLED=ON` | 2420 B | 256 B | 59.1% of 4 KB flash |
| Firmware + malloc | `-Os`, LTO, [`examples/malloc`](../examples/malloc/) (`barestm::firmware_direct` + `barestm::malloc`) | 1688 B | 284 B | 5.2% of 32 KB flash, 4.6% of 6 KB SRAM |
| Firmware + RTOS | `-Os`, LTO, [`examples/rtos_preempt`](../examples/rtos_preempt/) (`barestm::firmware_direct` + `barestm::rtos_preempt`) | 2396 B | 1392 B | 7.3% of 32 KB flash, 22.7% of 6 KB SRAM |
| Firmware + log | `-Os`, LTO, [`examples/custom_fw`](../examples/custom_fw/) (`barestm::log_usart` + `LOG_*` output) | 940 B | 256 B | 2.9% of 32 KB flash, 4.2% of 6 KB SRAM |

Every image's SRAM includes the 128 B boot data and the
[crash stack](#crash-capture) (128 B, or 192 B with the UART report); a
bootloader without RTT has nothing else.
RTT adds 344 B of [buffers](consume.md#rtt-logging) at the default
`RTT_BUFFER_SIZE=256`. Runtime stack usage is not counted.
Malloc adds a few bytes of example `.bss`; the heap is the leftover RAM at
runtime (see [malloc.md](malloc.md)) and is **not** a sized ELF section here.
RTOS adds the 128 B idle stack, two 384 B example task stacks, TCBs, and
kernel queues.

Refresh (from the repo root, after the matching configure/build):

```bash
cmake/size_report.sh build/release/bootloader/bootloader.elf \
    4096 6144 32768 128
```

## Reset and handoff

1. Hardware reset loads MSP and `isr_reset` from the table at `0x08000000`
   (bootloader or a direct-reset image).
2. `isr_reset` masks IRQs, records the reset cause in the boot data,
   copies `.data`, clears `.bss`, unmasks IRQs, calls `main()`.
3. Bootloader `main` verifies the footer at `FW_FOOTER_BASE`. On success,
   `fw_jump()` clears NVIC, sets `SCB_VTOR = FW_BASE`, and branches to the
   firmware reset handler.
4. Firmware `isr_reset` runs the same CRT against the handoff MEMORY map.

IAP and diagnostics: [iap.md](iap.md).

## Optional preemptive kernel

`barestm::rtos_preempt` is an opt-in static-task kernel (MSP for kernel/ISRs,
PSP for tasks, PendSV switch, 1 ms SysTick). Firmware that does not link it
keeps the weak `isr_pendsv` / `isr_systick` aliases of `isr_default`. It cannot share an
image with `barestm::malloc`. Details: [rtos.md](rtos.md).

## Vector table

The device pack's [vectors.c](../device/stm32c011xx/vectors.c) holds the
table and a weak alias of `isr_default` for every exception and IRQ except
reset, NMI and HardFault. `isr_reset` lives in
[core/startup.c](../core/startup.c); weak `isr_hardfault` / `isr_nmi` are
crash-capture entries in
[device/arch/armv6m/exc_entry.S](../device/arch/armv6m/exc_entry.S).
IVT size and 128-byte VTOR alignment are asserted in
[device/stm32c011xx/linker/ivt.ld](../device/stm32c011xx/linker/ivt.ld).

## Crash capture

Every crash ends in one place: the record is committed to the
[boot data](#boot-data), optionally sent over UART
(`CRASH_DUMP_UART_ENABLED`, when the image started the console), then the
CPU halts. A running IWDG or WWDG then resets the MCU and the bootloader
reports any record not already sent; without one the CPU stays halted for
a debugger. Every path enters `crash_dump_save` in
[device/arch/armv6m/exc_entry.S](../device/arch/armv6m/exc_entry.S), which
switches to a dedicated stack (`CRASH_STACK_SIZE`, in `.bss`) so the capture
cannot overwrite the frame it copies; frames that overlap it are recorded as
invalid.

| Entry | `fault_type` | `aux` | Stacked frame (interrupted PC) |
| --- | --- | --- | --- |
| `isr_hardfault`, `isr_nmi` | 3, 2 (exception number) | 0 | yes |
| Checked ISR (`EXC_CHECKED_ISR`) when its service returns nonzero, e.g. `isr_wwdg` | Exception number from IPSR (16 + IRQn) | Service's reason, e.g. `WWDG_CRASH_EWI` | yes |
| `isr_default` (unhandled exception or IRQ) | Exception number from IPSR (16 + IRQn) | 0 | no |
| `system_panic()` (detected bug) | `CRASH_FAULT_PANIC` | Caller address | no |
| `crash_dump_capture(type, aux)` (software-detected failure) | Caller's choice, e.g. `CRASH_FAULT_RTOS_WDG` | Caller's choice, e.g. RTOS task | no |

`fault_type` values below `CRASH_FAULT_SW_BASE` (0x200) are exception
numbers; software codes start there. For a software code, `icsr` bits 8:0
give the exception that was active (0 = thread mode).

`system_halt()` is a deliberate stop: it records nothing.

To read a record over UART (`CRASH_DUMP_UART_ENABLED`), look for `CRASH`
followed by one `name=0x...` line per field: `type`, `status` (1 = stacked
frame valid), `pc`, `lr`, `sp`, `eret`, `r0`-`r3`, `r12`, `xpsr`, `aux`,
`cfsr`, `hfsr`, `mmfar`, `bfar` (0 on ARMv6-M), `r4`-`r11`, `msp`, `psp`,
`icsr`, and `reset` (the reset cause). In a debugger,
`p/x *(bootdata_t *)0x20000000` prints the whole boot data; a report
clears only `magic`, so the fields stay readable afterwards.
`arm-none-eabi-addr2line -e <image>.elf <pc>` maps `pc` or `lr` to source.
