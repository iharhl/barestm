# Examples

Minimal apps that act as standalone consumer (aka external) firmware projects.
See the [consumption guide](../docs/consume.md) for requirements,
package setup, and options.

| Example | Demonstrates | Check on hardware |
| --- | --- | --- |
| [direct_fw](direct_fw/) | Minimal direct-reset firmware | `application_started == 1` |
| [malloc](malloc/) | Allocation, growth, zeroing, and freeing | `allocation_status == 0`, `observed == 0` |
| [custom_fw](custom_fw/) | Custom linker script and USART logging | USART1 prints `FW: custom fw`, then `0xBABAFAFA` |
| [rtos_preempt](rtos_preempt/) | Tasks, ISR semaphore, ceiling mutex | `hard_count`, `bg_count`, `irq_count`, `shared_count` increase |
| [watchdog](watchdog/) | Independent (`iwdg_fw`) and window (`wwdg_fw`) watchdogs | Work count increases; set `stall_work = 1` to trigger reset |
| [log_rtt](log_rtt/) | RTT logging | RTT channel 0 prints `RTT: RTT0x00000003` |
| [handoff](handoff/) | FetchContent, bootloader handoff, CRC packaging, UART IAP | `application_started == 1` after bootloader reset |
| [crc](crc/) | Hardware CRC known answers | `crc_status == 0`, `observed_crc == 0xAFF19057` |

## Build and run

Each example has a `debug` configure/build preset:

```bash
cd example/log_rtt
cmake --preset debug
cmake --build --preset debug
```

Replace `log_rtt` with the example you want. Outputs are in that example's
`build/debug`; use the ELF for debugging and HEX for flashing. Editor setup:
[VS Code examples](../docs/vscode.md#standalone-examples).

To reuse an example, follow [Starting from an example](../docs/consume.md#starting-from-an-example).

## Handoff and IAP

Handoff's Debug preset enables IAP and UART crash reporting. After building it,
program these files from `example/handoff/build/debug`:

- `barestm/bootloader/bootloader_packaged.hex`
- `handoff_fw_packaged.hex`

Start [fw-update](../tools/README.md#uart-update-iap) with
`example/handoff/build/debug/handoff_fw_packaged.bin`. Set `request_update = 1`
in the debugger and resume: the firmware resets into the bootloader update loop.
Wiring and protocol: [IAP guide](../docs/iap.md).
