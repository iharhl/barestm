# Independent watchdog — register reference

Base: `0x40003000`. The independent watchdog runs from LSI.
Allow for [oscillator tolerance](electrical.md) in the timeout. Once started, it
cannot be stopped by ordinary software; debug freeze is a separate control.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [IWDG_KR](#iwdg_kr) | Unlock configuration, start the watchdog or refresh it with keys. | ch 22.4.1 |
| [IWDG_PR](#iwdg_pr) | Divide the LSI watchdog clock. | ch 22.4.2 |
| [IWDG_RLR](#iwdg_rlr) | Set the watchdog reload value and timeout. | ch 22.4.3 |
| [IWDG_SR](#iwdg_sr) | Check whether synchronized configuration updates have finished. | ch 22.4.4 |
| [IWDG_WINR](#iwdg_winr) | Set the earliest permitted refresh window. | ch 22.4.5 |

## Registers

### IWDG_KR

Offset: `0x00`. Reset: `0x0000 0000`. [RM0490 ch 22.4.1](../../stm32c0-ref-manual.pdf#page=635).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `KEY` | w | Key value (write only, read 0x0000).<br>These bits must be written by software at regular intervals with the key value 0xAAAA, otherwise the watchdog generates a reset when the counter reaches 0. |

### IWDG_PR

Offset: `0x04`. Reset: `0x0000 0000`. [RM0490 ch 22.4.2](../../stm32c0-ref-manual.pdf#page=636).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:3 | Reserved | — | Reserved; preserve the reset value. |
| 2:0 | `PR` | rw | Prescaler divider.<br>`000`: Divider /4<br>`001`: Divider /8<br>`010`: Divider /16<br>`011`: Divider /32<br>`100`: Divider /64<br>`101`: Divider /128<br>`110`: Divider /256<br>`111`: Divider /256<br>Write access protected see ch 22.3.4: Register access protection. They are written by software to select the prescaler divider feeding the counter clock. PVU bit of the IWDG status register (IWDG_SR) must be reset in order to be able to change the prescaler divider. This value may not be up to date/valid if a write operation to this register is ongoing. For this reason the value read from this register is valid only when the PVU bit in the IWDG status register (IWDG_SR) is reset. |

### IWDG_RLR

Offset: `0x08`. Reset: `0x0000 0FFF`. [RM0490 ch 22.4.3](../../stm32c0-ref-manual.pdf#page=637).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:12 | Reserved | — | Reserved; preserve the reset value. |
| 11:0 | `RL` | rw | Watchdog counter reload value.<br>Write access protected see Register access protection. They are written by software to define the value to be loaded in the watchdog counter each time the value 0xAAAA is written in the IWDG key register (IWDG_KR). The watchdog counter counts down from this value. The timeout period is a function of this value and the clock prescaler. Refer to the datasheet for the timeout information. The RVU bit in the IWDG status register (IWDG_SR) must be reset to be able to change the reload value. This value may not be up to date/valid if a write operation to this register is ongoing on it. For this reason the value read from this register is valid only when the RVU bit in the IWDG status register (IWDG_SR) is reset. |

### IWDG_SR

Offset: `0x0C`. Reset: `0x0000 0000`. [RM0490 ch 22.4.4](../../stm32c0-ref-manual.pdf#page=638).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:3 | Reserved | — | Reserved; preserve the reset value. |
| 2 | `WVU` | r | Watchdog counter window value update.<br>Set by hardware to indicate that an update of the window value is ongoing. It is reset by hardware when the reload value update operation is completed in the VDD voltage domain (takes up to five prescaled clock cycles). Window value can be updated only when WVU bit is reset. |
| 1 | `RVU` | r | Watchdog counter reload value update.<br>Set by hardware to indicate that an update of the reload value is ongoing. It is reset by hardware when the reload value update operation is completed in the VDD voltage domain (takes up to five prescaled clock cycles). Reload value can be updated only when RVU bit is reset. |
| 0 | `PVU` | r | Watchdog prescaler value update.<br>Set by hardware to indicate that an update of the prescaler value is ongoing. It is reset by hardware when the prescaler update operation is completed in the VDD voltage domain (takes up to five LSI clock cycles). Prescaler value can be updated only when PVU bit is reset. If several reload, prescaler, or window values are used by the application, it is mandatory to wait until RVU bit is reset before changing the reload value, to wait until PVU bit is reset before changing the prescaler value, and to wait until WVU bit is reset before changing the window value. However, after updating the prescaler and/or the reload/window value it is not necessary to wait until RVU or PVU or WVU is reset before continuing code execution except in case of low-power mode entry. |

### IWDG_WINR

Offset: `0x10`. Reset: `0x0000 0FFF`. [RM0490 ch 22.4.5](../../stm32c0-ref-manual.pdf#page=639).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:12 | Reserved | — | Reserved; preserve the reset value. |
| 11:0 | `WIN` | rw | Watchdog counter window value.<br>Write access protected, see ch 22.3.4, they contain the high limit of the window value to be compared with the downcounter. To prevent a reset, the downcounter must be reloaded when its value is lower than the window register value and greater than 0x0 The WVU bit in the IWDG status register (IWDG_SR) must be reset in order to be able to change the reload value. This value may not be valid if a write operation to this register is ongoing. For this reason the value read from this register is valid only when the WVU bit in the IWDG status register (IWDG_SR) is reset. |

[Reference index](../README.md)
