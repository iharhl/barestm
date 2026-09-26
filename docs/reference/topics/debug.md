# Debug support — register reference

DBG base: `0x40015800`. SWD pins are package-dependent alternate functions.

Use debug control and peripheral-freeze registers to define behavior while the CPU is halted. Debug freeze is distinct from ordinary clock gating and power-mode behavior. Watchdog/timer tests can behave differently with a debugger attached.

The chapter also documents core debug components. Retain their privilege/access restrictions and device support limits rather than treating every debug address as an ordinary peripheral register.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [DBG_IDCODE](#dbg_idcode) | Read device and silicon revision identifiers. | ch 30.10.1 |
| [DBG_CR](#dbg_cr) | Control debug behavior in low-power modes. | ch 30.10.2 |
| [DBG_APB_FZ1](#dbg_apb_fz1) | Freeze selected APB bank 1 peripherals while the core is halted. | ch 30.10.3 |
| [DBG_APB_FZ2](#dbg_apb_fz2) | Freeze selected APB bank 2 peripherals while the core is halted. | ch 30.10.4 |

## Registers

### DBG_IDCODE

Offset: `0x00`. Reset: `0xUUUU UUUU`. [RM0490 ch 30.10.1](../../stm32c0-ref-manual.pdf#page=1009).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | `REV_ID` | r | Device revision.<br>Refer to the device errata sheets ES0569 (STM32C011xx), ES0568 (STM32C031xx), ES0624 (STM32C051xx), ES0618 (STM32C071xx), and ES0625 (STM32C09xxx). |
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11:0 | `DEV_ID` | r | Device identifier.<br>This field indicates the device ID. |

### DBG_CR

Offset: `0x0000 0004`. Reset: `0x0000 0000`. [RM0490 ch 30.10.2](../../stm32c0-ref-manual.pdf#page=1010).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:3 | Reserved | — | Reserved; preserve the reset value. |
| 2 | `DBG_STANDBY` | rw | Debug Standby and Shutdown modes.<br>`0`: Digital part powered. From software point of view, exiting Standby and Shutdown modes is identical as fetching reset vector (except for status bits indicating that the MCU exits Standby)<br>`1`: Digital part powered and FCLK and HCLK running, derived from the internal RC oscillator remaining active. The MCU generates a system reset so that exiting Standby and Shutdown has the same effect as starting from reset.<br>Debug options in Standby or Shutdown mode. |
| 1 | `DBG_STOP` | rw | Debug Stop mode.<br>`0`: All clocks disabled, including FCLK and HCLK. Upon Stop mode exit, the CPU is clocked by the HSI internal RC oscillator.<br>`1`: FCLK and HCLK running, derived from the internal RC oscillator remaining active. If Systick is enabled, it may generate periodic interrupt and wake up events.<br>Debug options in Stop mode. Upon Stop mode exit, the software must re-establish the desired clock configuration. |
| 0 | Reserved | — | Reserved; preserve the reset value. |

### DBG_APB_FZ1

Offset: `0x08`. Reset: `0x0000 0000`. [RM0490 ch 30.10.3](../../stm32c0-ref-manual.pdf#page=1010).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:22 | Reserved | — | Reserved; preserve the reset value. |
| 21 | `DBG_I2C1_SMBUS_TIMEOUT` | rw | SMBUS timeout when core is halted.<br>`0`: Same behavior as in normal mode<br>`1`: The SMBUS timeout is frozen |
| 20:13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `DBG_IWDG_STOP` | rw | Clocking of IWDG counter when the core is halted.<br>`0`: Enable<br>`1`: Disable<br>This bit enables/disables the clock to the counter of IWDG when the core is halted: |
| 11 | `DBG_WWDG_STOP` | rw | Clocking of WWDG counter when the core is halted.<br>`0`: Enable<br>`1`: Disable<br>This bit enables/disables the clock to the counter of WWDG when the core is halted: |
| 10 | `DBG_RTC_STOP` | rw | Clocking of RTC counter when the core is halted.<br>`0`: Enable<br>`1`: Disable<br>This bit enables/disables the clock to the counter of RTC when the core is halted: |
| 9:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `DBG_TIM3_STOP` | rw | Clocking of TIM3 counter when the core is halted.<br>`0`: Enable<br>`1`: Disable<br>This bit enables/disables the clock to the counter of TIM3 when the core is halted: |
| 0 | Reserved | — | Reserved on C011 (family field `DBG_TIM2_STOP`); preserve the reset value. |

### DBG_APB_FZ2

Offset: `0x0C`. Reset: `0x0000 0000`. [RM0490 ch 30.10.4](../../stm32c0-ref-manual.pdf#page=1012).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:19 | Reserved | — | Reserved; preserve the reset value. |
| 18 | `DBG_TIM17_STOP` | rw | Clocking of TIM17 counter when the core is halted.<br>`0`: Enable<br>`1`: Disable<br>This bit enables/disables the clock to the counter of TIM17 when the core is halted: |
| 17 | `DBG_TIM16_STOP` | rw | Clocking of TIM16 counter when the core is halted.<br>`0`: Enable<br>`1`: Disable<br>This bit enables/disables the clock to the counter of TIM16 when the core is halted: |
| 16 | Reserved | — | Reserved on C011 (family field `DBG_TIM15_STOP`); preserve the reset value. |
| 15 | `DBG_TIM14_STOP` | rw | Clocking of TIM14 counter when the core is halted.<br>`0`: Enable<br>`1`: Disable<br>This bit enables/disables the clock to the counter of TIM14 when the core is halted: |
| 14:12 | Reserved | — | Reserved; preserve the reset value. |
| 11 | `DBG_TIM1_STOP` | rw | Clocking of TIM1 counter when the core is halted.<br>`0`: Enable<br>`1`: Disable<br>This bit enables/disables the clock to the counter of TIM1 when the core is halted: |
| 10:0 | Reserved | — | Reserved; preserve the reset value. |

[Reference index](../README.md)
