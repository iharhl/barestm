# UART in-application programming (IAP)

IAP updates the firmware over a serial port, without a debug probe. The
bootloader receives a packaged image from a host, writes it to flash, checks
it, and starts it. If an update fails, the device stays in the bootloader and
waits for another attempt.

IAP is opt-in:
```
-DBL_IAP_ENABLED=ON
```

Packaging an image and running the updater:
[tools/README.md](../tools/README.md#uart-update-iap). Implementation:
[`bootloader/iap.c`](../bootloader/iap.c).

## Wiring

USART1, 8N1 at `CONSOLE_BAUD_RATE` (default 115200). On the C011 it uses PA0
(TX) and PA1 (RX). The port is shared with the diagnostics log and crash
reports.

## Boot flow

![Bootloader flow with IAP](images/iap-boot-flow.svg)

After a reset, the bootloader listens for a host for 200 ms. If none connects,
it checks the installed firmware and starts it, so IAP adds 200 ms to a normal
boot.

Firmware can ask for an update by calling `bootdata_iap_enter()`. The device
resets and the bootloader waits for the host with no time limit.

The bootloader also waits with no time limit when the firmware is missing or
damaged. To recover the device, run the updater again.

## Protocol

1. The host sends the 4-byte `FW_MAGIC` and the image's 8-byte version.
2. If the version is accepted, the bootloader erases the firmware and replies
   `K`.
3. The host sends the whole packaged image, exactly `FW_SIZE` bytes.
4. The bootloader writes the image and checks it. A second `K` means the new
   firmware is valid and about to start.

Any failure is `N` followed by a one-byte status:

| Value | Name | Cause |
| ----- | ---- | ----- |
| 1 | `FW_ERR_MAGIC` | Image has no footer |
| 2 | `FW_ERR_VERSION` | Version rejected, see [Version check](#version-check) |
| 3 | `FW_ERR_SIZE` | Size in the footer is out of range |
| 4 | `FW_ERR_IVT` | Vector table is invalid |
| 5 | `FW_ERR_CRC` | Image is corrupted |
| 6 | `FW_ERR_ARG_NULL` | Internal error |
| 7 | `FW_ERR_FLASH` | Flash could not be erased or written |
| 8 | `FW_ERR_TIMEOUT` | Host stopped sending for 500 ms |

## Version check

Only the major version is compared. An image with the same or a newer major is
accepted. An older major is rejected before anything is erased, and the
installed firmware keeps running.

The check is skipped when the installed firmware is damaged, so an update can
always recover the device. An image whose major version cannot be read is
always rejected.

## Tradeoffs

**Erase before transfer.** There is only one firmware slot and the image does
not fit in SRAM, so the old firmware is erased before the new one arrives. The
footer is written last, which makes an interrupted update fail the next check.
The device then waits in the bootloader for another attempt, but it has no
firmware to run until one succeeds.

**Full-slot transfer.** The image size is in the footer, which arrives last, so
the bootloader cannot know it in advance. Every update erases the whole slot
and sends it all including padding, however small the firmware is. On the C011
that is 28 KB, about 2.5 s at 115200 baud. `fw-update` refuses an image without
the padding.

**No per-frame checksum.** The host sends raw bytes, without the packets and
resends of a protocol like XMODEM. This keeps the bootloader small, but errors
only show up in the final image check, and a single bad byte means resending
the full image.

**Software bounds only.** The bootloader refuses to erase or write outside the
firmware slot, but its own flash pages are not write-protected in hardware. To
protect them on the C011, set write protection on pages 0–1 in the option
bytes. In STM32CubeProgrammer, use WRP area A, start page 0, end page 1. With
J-Link, use SEGGER Device Provisioner and its STM32xx pack, where `0xFF01FF00`
selects the same two pages:

```
DevPro -operation WriteOptionBytes -if SWD -speed 4000 \
  -SetConfigVal "OptionName=FLASH_WRP1AR" \
  -SetConfigVal "Value=0xFF01FF00" \
  -ScriptFile PCode_DevPro_ST_STM32C0.pex
```

Clear the protection before rewriting the bootloader.

**Reset clock only.** The bootloader stays on the clock the device resets to.
Its baud rate and timeouts are computed at build time from
`SYSTEM_CORE_CLOCK_HZ`, which the device pack sets, so changing the clock at
runtime would break both.
