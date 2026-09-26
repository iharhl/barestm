# Window watchdog — register reference

Base: `0x40002C00`. Refresh must occur inside the permitted counter window.
Both an early refresh and expiration cause reset. See [debug support](debug.md)
for freeze controls.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [WWDG_CR](#wwdg_cr) | Activate the watchdog and reload its downcounter. | ch 23.5.1 |
| [WWDG_CFR](#wwdg_cfr) | Set the prescaler, refresh window and early-wakeup interrupt. | ch 23.5.2 |
| [WWDG_SR](#wwdg_sr) | Read and clear the early-wakeup flag. | ch 23.5.3 |

## Registers

### WWDG_CR

Offset: `0x000`. Reset: `0x0000 007F`. [RM0490 ch 23.5.1](../../stm32c0-ref-manual.pdf#page=644).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | Reserved | — | Reserved; preserve the reset value. |
| 7 | `WDGA` | rs | Activation bit.<br>`0`: Watchdog disabled<br>`1`: Watchdog enabled<br>Set by software and only cleared by hardware after a reset. When WDGA = 1, the watchdog can generate a reset. |
| 6:0 | `T` | rw | 7-bit counter (MSB to LSB).<br>These bits contain the value of the watchdog counter, decremented every (4096 x 2WDGTB[2:0]) PCLK cycles. A reset is produced when it is decremented from 0x40 to 0x3F (T6 becomes cleared). |

### WWDG_CFR

Offset: `0x004`. Reset: `0x0000 007F`. [RM0490 ch 23.5.2](../../stm32c0-ref-manual.pdf#page=645).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:14 | Reserved | — | Reserved; preserve the reset value. |
| 13:11 | `WDGTB` | rw | Timer base.<br>`000`: CK counter clock (PCLK div 4096) div 1<br>`001`: CK counter clock (PCLK div 4096) div 2<br>`010`: CK counter clock (PCLK div 4096) div 4<br>`011`: CK counter clock (PCLK div 4096) div 8<br>`100`: CK counter clock (PCLK div 4096) div 16<br>`101`: CK counter clock (PCLK div 4096) div 32<br>`110`: CK counter clock (PCLK div 4096) div 64<br>`111`: CK counter clock (PCLK div 4096) div 128<br>The timebase of the prescaler can be modified as follows: |
| 10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `EWI` | rs | Early wake-up interrupt enable.<br>Set by software and cleared by hardware after a reset. When set, an interrupt occurs whenever the counter reaches the value 0x40. |
| 8:7 | Reserved | — | Reserved; preserve the reset value. |
| 6:0 | `W` | rw | 7-bit window value.<br>These bits contain the window value to be compared with the down-counter. |

### WWDG_SR

Offset: `0x008`. Reset: `0x0000 0000`. [RM0490 ch 23.5.3](../../stm32c0-ref-manual.pdf#page=646).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `EWIF` | rc_w0 | Early wake-up interrupt flag.<br>Set by hardware when the counter has reached the value 0x40. It must be cleared by software by writing 0. Writing 1 has no effect. |

[Reference index](../README.md)
