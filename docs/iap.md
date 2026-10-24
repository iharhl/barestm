# UART in-application programming (IAP)

Opt-in firmware update over USART1. Source of truth:
[`bootloader/iap.c`](../bootloader/iap.c) / [`bootloader/iap.h`](../bootloader/iap.h).
Host tool: [`tools/fw_update.py`](../tools/fw_update.py).

Enable with:
```
-DBL_IAP_ENABLED=ON
```

## Wiring and clock

- USART1 on PA0 (TX) / PA1 (RX), `CONSOLE_BAUD_RATE` (default 115200)
  8N1, shared with the diagnostics log.
- PA1 has a pull-up so a floating RX line does not look like
  start bits.
- Bootloader `main` performs the single `usart_console_init()` when IAP,
  the USART diag log, or crash-dump UART is enabled.
- The bootloader does not change the reset clock: HSI48 / HSIDIV=4
  -> 12 MHz (`SYSTEM_CORE_CLOCK_HZ`). IAP SysTick (1 ms) and USART BRR
  both use that one CMake value.

## State machine

```mermaid
flowchart TD
    boot["reset: main (usart_console_init)"] --> iapReq{IAP request?}
    iapReq -->|yes| clearReq["clear iap_request"]
    iapReq -->|no| dump{crash dump?}
    clearReq --> dump
    dump -->|yes| dumpOut["report if UART, always clear magic"]
    dumpOut --> initHw
    dump -->|no| initHw[crc_init]
    initHw --> forced{"IAP request?"}
    forced -->|yes| listenForever
    forced -->|no| window{"magic within 200 ms?"}
    window -->|yes| preVerify["fw_verify installed slot"]
    preVerify --> update["iap_update(slot_ok): gate, erase, ACK, receive, program"]
    window -->|no| verify
    update --> verify[fw_verify]
    verify -->|FW_OK| reportOk["iap_report ACK if host waiting"]
    reportOk --> jump[fw_jump]
    verify -->|error| reportNak["iap_report NAK if host waiting"]
    reportNak --> logFail[log fail code]
    logFail --> listenForever{"iap_listen forever"}
    listenForever -->|magic| updateBad["iap_update(0): skip gate, erase, ACK, receive, program"]
    updateBad --> verify
```

After reset, bootloader establishes a 200 ms window during which the host
can send an update request. Firmware can skip the 200 ms window by writing
`BOOTDATA_IAP_MAGIC` into the boot data and resetting
(`bootdata_iap_enter()`). The bootloader honors that before the dump
report, then listens forever. An invalid image also waits forever.

Dump magic is always cleared after the report attempt so an unattended
board does not stay bricked on the dump marker. Boot then continues to
verify/jump (a crashing image can reset-loop).

## Protocol

1. Host sends little-endian `FW_MAGIC` (pack identity from `layout.h`)
   plus the 8-byte NUL-padded footer version.
2. If the version check passes, the bootloader erases the `FW_SIZE`
   firmware slot and sends ACKs `K`.
3. Host sends exactly `FW_SIZE` bytes (a packaged image). Bootloader rejects
   any other size.
4. The bootloader programs `FLASH_PROGRAM_SIZE` granules, then `main` verifies
   the slot once. The second `K` means new firmware image is verified and we are about to jump.
5. Failure is `N` plus a one-byte `fw_status_t`.

Possible status (`fw_status_t`):

| Value | Name | Cause |
| ----- | ---- | ------------- |
| 0 | `FW_OK` | Programmed image verified |
| 1 | `FW_ERR_MAGIC` | No footer / erased slot |
| 2 | `FW_ERR_VERSION` | Incoming major too old, or unparsable |
| 3 | `FW_ERR_SIZE` | Footer `image_size` out of range |
| 4 | `FW_ERR_IVT` | Vector table rejected |
| 5 | `FW_ERR_CRC` | Payload CRC mismatch |
| 6 | `FW_ERR_ARG_NULL` | Internal |
| 7 | `FW_ERR_FLASH` | Unlock / erase / program failed |
| 8 | `FW_ERR_TIMEOUT` | Host stalled (500 ms/byte) |

Each received byte has a 500 ms SysTick timeout. A `Ctrl+C` or dropped
adapter NAKs `FW_ERR_TIMEOUT` instead of spinning with the slot erased
and interrupts disabled.

## Version policy

`main` owns every `fw_verify()` call and passes the result into
`iap_update(slot_ok)`:

- Unparsable incoming major -> NAK `FW_ERR_VERSION`, no erase.
- `slot_ok == 0` (installed image failed verify, or recovery listen)
  -> skip the check; recovery is never blocked, including a corrupt
  image whose footer magic is still intact.
- `slot_ok != 0` and installed major unparsable -> accept.
- `slot_ok != 0` and both parse -> accept if incoming major >= installed
  major; a lower major is NAK'd without erase. Minor and patch are not
  compared.

On the 200 ms boot window, `main` verifies once before the gate
when magic matches. After programming, the same `fw_verify()`
in `main` decides jump vs fail and is reported to the host. The 
recovery loop already knows the slot failed, so it calls
`iap_update(0)` with no extra CRC pass.

## Tradeoffs

**Erase-before-ACK.** There is no second slot and the image does not fit in
SRAM. The footer is programmed last, so an interrupted transfer fails closed
on `FW_ERR_MAGIC`. Recovery is the forever-listen loop (`fw-update` again).
A reset or power loss during the transfer leaves no bootable application.

**Full-slot transfer.** The bootloader does not know the image size: it
counts `FW_SIZE` bytes, and the footer that holds the size arrives last, at
its fixed address at the end of the slot. Every update therefore erases all
14 firmware pages and sends 28 KB (~2.4 s at 115200), padding included,
regardless of payload size. A stream without the padding is an interrupted
transfer: `FW_ERR_TIMEOUT`, then the erase-before-ACK recovery above.

**No per-frame checksum.** The host streams raw bytes; the bootloader
programs each `FLASH_PROGRAM_SIZE` granule as it arrives. There is no
XMODEM-style framing (chunk header, per-frame CRC, ACK/NAK, resend
one chunk).
That keeps the IAP state machine small. Errors surface only at the
final image CRC (or a flash status bit), so a dropped byte costs a
full 28 KB retransmit.

**Software bounds only.** `iap_erase_fw()` / `iap_program_granule()`
in [`bootloader/iap.c`](../bootloader/iap.c) reject pages below
`FW_START_PAGE` and addresses outside `[FW_BASE, FW_BASE+FW_SIZE)`.
The bootloader pages are not write protected by option bytes (WRP).

To lock bootloader pages 0–1 (2 KB pages, 4 KB) from a host, program
`FLASH_WRP1AR` with start page 0 and end page 1 (`WRP1A_STRT=0`,
`WRP1A_END=1`, typically `0xFF01FF00` with unused bits left 1). SEGGER
Device Provisioner (J-Link pack `PCode_DevPro_ST_STM32C0.pex`):

```
DevPro -operation WriteOptionBytes -if SWD -speed 4000 \
  -SetConfigVal "OptionName=FLASH_WRP1AR" \
  -SetConfigVal "Value=0xFF01FF00" \
  -ScriptFile PCode_DevPro_ST_STM32C0.pex
```

STM32CubeProgrammer: WRP area A, start page 0, end page 1. Mass-erase and
`flash_all` fail while those pages are protected; clear WRP (or
`PerformUnlock`) before rewriting the bootloader.

**12 MHz reset clock.** Tick reload and USART BRR are compiled from
`SYSTEM_CORE_CLOCK_HZ`. HSIDIV should not be changed in the bootloader at
runtime.
