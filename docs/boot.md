# Boot and crash handling

How the bootloader starts firmware and what is kept across a reset or crash.
The README covers [boot options](../README.md#boot-options) and the
[memory layout](../README.md#memory-layout).

## Bootloader handoff

On each boot in handoff mode, the bootloader:

1. Clears any crash record left in the [boot data](#boot-data), reporting it
   over UART if enabled.
2. Accepts a firmware update, if [IAP](iap.md) is built in.
3. Verifies the firmware using its footer: size, vector table and CRC.
4. Stops the interrupts and peripherals it used, switches to the firmware's
   vector table and jumps to its reset handler. The firmware then runs its own
   startup, as after a reset.

If verification fails, the bootloader halts, or with IAP waits for a new image.

The base bootloader only verifies and jumps. IAP, logging and UART crash
reports are [build options](consume.md#cache-options), each with a
[flash cost](footprint-and-performance.md#bootloader).

## Boot data

The first 128 B of SRAM hold `bootdata_t`
([core/bootdata.h](../core/bootdata.h)). The C runtime never initializes
it, so one image can pass information to the next across a reset or the
bootloader handoff:

| Field | Written by | Read by |
| --- | --- | --- |
| `crash` (`crash_dump_t`) | [Crash capture](#crash-capture) | Bootloader report (then cleared), debugger |
| `iap_request` | `bootdata_iap_enter()` | Bootloader, via `bootdata_iap_consume()` (read and clear) |
| `reset_cause` | `isr_reset` of the first image after a hardware reset | `bootdata_reset_cause()` |

A power-on reset invalidates the crash record and IAP request, because SRAM
content is then undefined. Bootloader and firmware must use the same layout.

## Crash capture

Every crash ends in one place: the record is committed to the
[boot data](#boot-data), optionally sent over UART, then the
CPU halts. A running IWDG or WWDG then resets the MCU and the bootloader
reports any record not already sent; without one the CPU stays halted for
a debugger.

| Entry | `fault_type` | `aux` | Stacked frame |
| --- | --- | --- | --- |
| `isr_hardfault`, `isr_nmi` | 3, 2 (exception number) | 0 | yes |
| Checked ISR (`EXC_CHECKED_ISR`) when its service returns nonzero, e.g. `isr_wwdg` | Exception number from IPSR (16 + IRQn) | Service's reason, e.g. `WWDG_CRASH_EWI` | yes |
| `isr_default` (unhandled exception or IRQ) | Exception number from IPSR (16 + IRQn) | 0 | no |
| `system_panic()` | `CRASH_FAULT_PANIC` | Caller address; if the panic call is its function's last instruction, this is the next function's first instruction, so look up `aux - 2` | no |
| `crash_dump_capture(type, aux)` (software-detected failure) | Caller's choice, e.g. `CRASH_FAULT_RTOS_WDG` | Caller's choice, e.g. RTOS task | no |

`fault_type` values below `CRASH_FAULT_SW_BASE` (0x200) are exception
numbers; software codes start there: `CRASH_FAULT_RTOS_WDG` (0x200, aux =
task TCB), `CRASH_FAULT_PANIC` (0x201, aux = caller address), and
`CRASH_FAULT_RTOS_STACK` (0x202, aux = task TCB).

`timestamp` (`time=` in the UART report) is what `crash_dump_timestamp_cb()`
returns: 0 by default. Override it with a clock read in the image's own
unit, e.g. `rtos_tick_count()`. It runs inside the fault handler, so it must
not block, call the RTOS or fault.
