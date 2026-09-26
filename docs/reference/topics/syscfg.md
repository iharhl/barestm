# System configuration — register reference

Base: `0x40010000`, including the reference base for ITLINE offsets.

Use the register table below for remapping, configuration and interrupt-line status. ITLINE registers help identify contributors to shared interrupt lines; they are distinct from the NVIC's enable/pending controls.

PA9/PA10 can replace the default PA11/PA12 mapping through `SYSCFG_CFGR1`. Check the package pin table before selecting an alternate function.

ITLINE bits report peripheral interrupt sources. Clear the source flag in the peripheral;
these registers do not replace NVIC pending/enable controls.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [SYSCFG_CFGR1](#syscfg_cfgr1) | Configure memory/pin remapping, infrared routing and I2C drive options. | ch 9.1.1 |
| [SYSCFG_CFGR2](#syscfg_cfgr2) | Enable the Cortex-M0+ lockup connection. | ch 9.1.2 |
| [SYSCFG_CFGR3](#syscfg_cfgr3) | Select the active GPIO on shared package pins. | ch 9.1.3 |
| [SYSCFG_ITLINE0](#syscfg_itline0) | Identify pending WWDG sources on IRQ 0. | ch 9.1.4 |
| [SYSCFG_ITLINE1](#syscfg_itline1) | Reserved on C011; retained to show the family register layout. | ch 9.1.5 |
| [SYSCFG_ITLINE2](#syscfg_itline2) | Identify pending RTC sources on IRQ 2. | ch 9.1.6 |
| [SYSCFG_ITLINE3](#syscfg_itline3) | Identify pending Flash sources on IRQ 3. | ch 9.1.7 |
| [SYSCFG_ITLINE4](#syscfg_itline4) | Identify pending RCC sources on IRQ 4. | ch 9.1.8 |
| [SYSCFG_ITLINE5](#syscfg_itline5) | Identify pending EXTI0–1 sources on IRQ 5. | ch 9.1.9 |
| [SYSCFG_ITLINE6](#syscfg_itline6) | Identify pending EXTI2–3 sources on IRQ 6. | ch 9.1.10 |
| [SYSCFG_ITLINE7](#syscfg_itline7) | Identify pending EXTI4–15 sources on IRQ 7. | ch 9.1.11 |
| [SYSCFG_ITLINE8](#syscfg_itline8) | Reserved on C011; retained to show the family register layout. | ch 9.1.12 |
| [SYSCFG_ITLINE9](#syscfg_itline9) | Identify pending DMA channel 1 sources on IRQ 9. | ch 9.1.13 |
| [SYSCFG_ITLINE10](#syscfg_itline10) | Identify pending DMA channels 2–3 sources on IRQ 10. | ch 9.1.14 |
| [SYSCFG_ITLINE11](#syscfg_itline11) | Identify pending DMAMUX sources on IRQ 11. | ch 9.1.15 |
| [SYSCFG_ITLINE12](#syscfg_itline12) | Identify pending ADC sources on IRQ 12. | ch 9.1.16 |
| [SYSCFG_ITLINE13](#syscfg_itline13) | Identify pending TIM1 break/update/trigger/commutation sources on IRQ 13. | ch 9.1.17 |
| [SYSCFG_ITLINE14](#syscfg_itline14) | Identify pending TIM1 capture/compare sources on IRQ 14. | ch 9.1.18 |
| [SYSCFG_ITLINE15](#syscfg_itline15) | Reserved on C011; retained to show the family register layout. | ch 9.1.19 |
| [SYSCFG_ITLINE16](#syscfg_itline16) | Identify pending TIM3 sources on IRQ 16. | ch 9.1.20 |
| [SYSCFG_ITLINE19](#syscfg_itline19) | Identify pending TIM14 sources on IRQ 19. | ch 9.1.21 |
| [SYSCFG_ITLINE20](#syscfg_itline20) | Reserved on C011; retained to show the family register layout. | ch 9.1.22 |
| [SYSCFG_ITLINE21](#syscfg_itline21) | Identify pending TIM16 sources on IRQ 21. | ch 9.1.23 |
| [SYSCFG_ITLINE22](#syscfg_itline22) | Identify pending TIM17 sources on IRQ 22. | ch 9.1.24 |
| [SYSCFG_ITLINE23](#syscfg_itline23) | Identify pending I2C1 sources on IRQ 23. | ch 9.1.25 |
| [SYSCFG_ITLINE24](#syscfg_itline24) | Reserved on C011; retained to show the family register layout. | ch 9.1.26 |
| [SYSCFG_ITLINE25](#syscfg_itline25) | Identify pending SPI1 sources on IRQ 25. | ch 9.1.27 |
| [SYSCFG_ITLINE26](#syscfg_itline26) | Reserved on C011; retained to show the family register layout. | ch 9.1.28 |
| [SYSCFG_ITLINE27](#syscfg_itline27) | Identify pending USART1 sources on IRQ 27. | ch 9.1.29 |
| [SYSCFG_ITLINE28](#syscfg_itline28) | Identify pending USART2 sources on IRQ 28. | ch 9.1.30 |
| [SYSCFG_ITLINE29](#syscfg_itline29) | Reserved on C011; retained to show the family register layout. | ch 9.1.31 |
| [SYSCFG_ITLINE30](#syscfg_itline30) | Reserved on C011; retained to show the family register layout. | ch 9.1.32 |
| [SYSCFG_ITLINE31](#syscfg_itline31) | Reserved on C011; retained to show the family register layout. | ch 9.1.33 |

## Registers

### SYSCFG_CFGR1

Offset: `0x00`. Reset: `0x0000 000X`. [RM0490 ch 9.1.1](../../stm32c0-ref-manual.pdf#page=196).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:25 | Reserved | — | Reserved; preserve the reset value. |
| 24 | `I2C_PC14_FMP` | rw | Fast-mode Plus (Fm+) enable for PC14.<br>`0`: Disable if not enabled through I2Cx_FMP<br>`1`: Enable |
| 23 | `I2C_PA10_FMP` | rw | Fast-mode Plus (Fm+) enable for PA10.<br>`0`: Disabled if not enabled through I2Cx_FMP<br>`1`: Enable |
| 22 | `I2C_PA9_FMP` | rw | Fast-mode Plus (Fm+) enable for PA9.<br>`0`: Disabled if not enabled through I2Cx_FMP<br>`1`: Enable |
| 21 | Reserved | — | Reserved on C011 (family field `I2C2_FMP`); preserve the reset value. |
| 20 | `I2C1_FMP` | rw | Fast-mode Plus (Fm+) enable for I2C1.<br>`0`: Disabled if not enabled through I2C_y_FMP<br>`1`: Enable |
| 19 | Reserved | — | Reserved on C011 (family field `I2C_PB9_FMP`); preserve the reset value. |
| 18 | Reserved | — | Reserved on C011 (family field `I2C_PB8_FMP`); preserve the reset value. |
| 17 | `I2C_PB7_FMP` | rw | Fast-mode Plus (Fm+) enable for PB7.<br>`0`: Disabled if not enabled through I2Cx_FMP<br>`1`: Enable |
| 16 | `I2C_PB6_FMP` | rw | Fast-mode Plus (Fm+) enable for PB6.<br>`0`: Disabled if not enabled through I2Cx_FMP<br>`1`: Enable |
| 15:8 | Reserved | — | Reserved; preserve the reset value. |
| 7:6 | `IR_MOD` | rw | IR Modulation Envelope signal selection.<br>`00`: TIM16<br>`01`: USART1<br>`10`: USART2<br>`11`: Reserved<br>This bitfield selects the signal for IR modulation envelope: |
| 5 | `IR_POL` | rw | IR output polarity selection.<br>`0`: Output of IRTIM (IR_OUT) is not inverted<br>`1`: Output of IRTIM (IR_OUT) is inverted |
| 4 | `PA12_RMP` | rw | PA12 pin remapping.<br>`0`: No remap (PA12)<br>`1`: Remap (PA10)<br>If the PINMUX4[1:0] bitfield of the SYSCFG_CFGR3 register is at 00, PA12_RMP must be kept at 0 to prevent conflict due to two GPIO outputs with different output levels connected to the same pin. |
| 3 | `PA11_RMP` | rw | PA11 pin remapping.<br>`0`: No remap (PA11)<br>`1`: Remap (PA9)<br>If the PINMUX2[1:0] bitfield of the SYSCFG_CFGR3 register is at 00, PA11_RMP must be kept at 0 to prevent conflict due to two GPIO outputs with different output levels connected to the same pin. |
| 2 | Reserved | — | Reserved; preserve the reset value. |
| 1:0 | `MEM_MODE` | rw | Memory mapping selection bits.<br>`x0`: Main flash memory<br>`01`: System flash memory<br>`11`: Embedded SRAM<br>Its reset value is determined by the boot mode configuration. |

### SYSCFG_CFGR2

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 9.1.2](../../stm32c0-ref-manual.pdf#page=198).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `LOCKUP_LOCK` | rw | Cortex®-M0+ LOCKUP enable.<br>`0`: Disable<br>`1`: Enable<br>Set by software and cleared by system reset. |

### SYSCFG_CFGR3

Offset: `0x3C`. Reset: `0x0000 0000`. [RM0490 ch 9.1.3](../../stm32c0-ref-manual.pdf#page=199).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:14 | Reserved | — | Reserved on C011 (family field `PINMUX7`); preserve the reset value. |
| 13:12 | Reserved | — | Reserved on C011 (family field `PINMUX6`); preserve the reset value. |
| 11:10 | `PINMUX5` | rw | C011 WLCSP12 ball F1: `00` PA3; `01` PA4; `10` PA5; `11` PA6. Reserved on other C011 packages. Effective only when FLASH_OPTR.SECURE_MUXING_EN = 1. |
| 9:8 | `PINMUX4` | rw | C011 WLCSP12 ball E2: `00` PA7; `01` PA12; other encodings reserved. Keep CFGR1.PA12_RMP = 0 while this field is 00. Reserved on other C011 packages. Effective only when FLASH_OPTR.SECURE_MUXING_EN = 1. |
| 7:6 | `PINMUX3` | rw | C011 SO8 pin 8: `00` PA14; `01` PB6; `10` PC15; `11` reserved. Reserved on other C011 packages. Effective only when FLASH_OPTR.SECURE_MUXING_EN = 1. |
| 5:4 | `PINMUX2` | rw | C011 SO8 pin 5: `00` PA8; `01` PA11; other encodings reserved. Keep CFGR1.PA11_RMP = 0 while this field is 00. Reserved on other C011 packages. Effective only when FLASH_OPTR.SECURE_MUXING_EN = 1. |
| 3:2 | `PINMUX1` | rw | C011 SO8 pin 4 / WLCSP12 ball F3: `00` PF2-NRST; `01` PA0; `10` PA1; `11` PA2. Reserved on other C011 packages. Effective only when FLASH_OPTR.SECURE_MUXING_EN = 1. |
| 1:0 | `PINMUX0` | rw | C011 SO8 pin 1: `00` PB7; `01` PC14; other encodings reserved. Reserved on other C011 packages. Effective only when FLASH_OPTR.SECURE_MUXING_EN = 1. |

SECURE_MUXING_EN defaults to 1. On C011, inactive GPIOs sharing a selected package pin are forced to digital input mode. With secure muxing disabled, software must prevent conflicting output drivers.

### SYSCFG_ITLINE0

Offset: `0x80`. Reset: `0x0000 0000`. [RM0490 ch 9.1.4](../../stm32c0-ref-manual.pdf#page=202).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `WWDG` | r | Window watchdog interrupt pending flag. |

### SYSCFG_ITLINE1

Offset: `0x84`. Reset: `0x0000 0000`. [RM0490 ch 9.1.5](../../stm32c0-ref-manual.pdf#page=203).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### SYSCFG_ITLINE2

Offset: `0x88`. Reset: `0x0000 0000`. [RM0490 ch 9.1.6](../../stm32c0-ref-manual.pdf#page=203).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `RTC` | r | RTC interrupt request pending (EXTI line 19). |
| 0 | Reserved | — | Reserved; preserve the reset value. |

### SYSCFG_ITLINE3

Offset: `0x8C`. Reset: `0x0000 0000`. [RM0490 ch 9.1.7](../../stm32c0-ref-manual.pdf#page=204).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `FLASH_ITF` | r | Flash interface interrupt request pending. |
| 0 | Reserved | — | Reserved; preserve the reset value. |

### SYSCFG_ITLINE4

Offset: `0x90`. Reset: `0x0000 0000`. [RM0490 ch 9.1.8](../../stm32c0-ref-manual.pdf#page=204).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | Reserved | — | Reserved on C011 (family field `CRS`); preserve the reset value. |
| 0 | `RCC` | r | Reset and clock control interrupt request pending. |

### SYSCFG_ITLINE5

Offset: `0x94`. Reset: `0x0000 0000`. [RM0490 ch 9.1.9](../../stm32c0-ref-manual.pdf#page=205).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `EXTI1` | r | EXTI line 1 interrupt request pending. |
| 0 | `EXTI0` | r | EXTI line 0 interrupt request pending. |

### SYSCFG_ITLINE6

Offset: `0x98`. Reset: `0x0000 0000`. [RM0490 ch 9.1.10](../../stm32c0-ref-manual.pdf#page=205).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `EXTI3` | r | EXTI line 3 interrupt request pending. |
| 0 | `EXTI2` | r | EXTI line 2 interrupt request pending. |

### SYSCFG_ITLINE7

Offset: `0x9C`. Reset: `0x0000 0000`. [RM0490 ch 9.1.11](../../stm32c0-ref-manual.pdf#page=205).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:12 | Reserved | — | Reserved; preserve the reset value. |
| 11 | `EXTI15` | r | EXTI line 15 interrupt request pending. |
| 10 | `EXTI14` | r | EXTI line 14 interrupt request pending. |
| 9 | `EXTI13` | r | EXTI line 13 interrupt request pending. |
| 8 | `EXTI12` | r | EXTI line 12 interrupt request pending. |
| 7 | `EXTI11` | r | EXTI line 11 interrupt request pending. |
| 6 | `EXTI10` | r | EXTI line 10 interrupt request pending. |
| 5 | `EXTI9` | r | EXTI line 9 interrupt request pending. |
| 4 | `EXTI8` | r | EXTI line 8 interrupt request pending. |
| 3 | `EXTI7` | r | EXTI line 7 interrupt request pending. |
| 2 | `EXTI6` | r | EXTI line 6 interrupt request pending. |
| 1 | `EXTI5` | r | EXTI line 5 interrupt request pending. |
| 0 | `EXTI4` | r | EXTI line 4 interrupt request pending. |

### SYSCFG_ITLINE8

Offset: `0xA0`. Reset: `0x0000 0000`. [RM0490 ch 9.1.12](../../stm32c0-ref-manual.pdf#page=206).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### SYSCFG_ITLINE9

Offset: `0xA4`. Reset: `0x0000 0000`. [RM0490 ch 9.1.13](../../stm32c0-ref-manual.pdf#page=206).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `DMA1_CH1` | r | DMA1 channel 1interrupt request pending. |

### SYSCFG_ITLINE10

Offset: `0xA8`. Reset: `0x0000 0000`. [RM0490 ch 9.1.14](../../stm32c0-ref-manual.pdf#page=207).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `DMA1_CH3` | r | DMA1 channel 3 interrupt request pending. |
| 0 | `DMA1_CH2` | r | DMA1 channel 2 interrupt request pending. |

### SYSCFG_ITLINE11

Offset: `0xAC`. Reset: `0x0000 0000`. [RM0490 ch 9.1.15](../../stm32c0-ref-manual.pdf#page=207).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | Reserved | — | Reserved on C011 (family field `DMA_CH7`); preserve the reset value. |
| 3 | Reserved | — | Reserved on C011 (family field `DMA_CH6`); preserve the reset value. |
| 2 | Reserved | — | Reserved on C011 (family field `DMA_CH5`); preserve the reset value. |
| 1 | Reserved | — | Reserved on C011 (family field `DMA_CH4`); preserve the reset value. |
| 0 | `DMAMUX` | r | DMAMUX interrupt request pending. |

### SYSCFG_ITLINE12

Offset: `0xB0`. Reset: `0x0000 0000`. [RM0490 ch 9.1.16](../../stm32c0-ref-manual.pdf#page=208).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `ADC` | r | ADC interrupt request pending. |

### SYSCFG_ITLINE13

Offset: `0xB4`. Reset: `0x0000 0000`. [RM0490 ch 9.1.17](../../stm32c0-ref-manual.pdf#page=208).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:4 | Reserved | — | Reserved; preserve the reset value. |
| 3 | `TIM1_BRK` | r | Timer 1 break interrupt request pending. |
| 2 | `TIM1_UPD` | r | Timer 1 update interrupt request pending. |
| 1 | `TIM1_TRG` | r | Timer 1 trigger interrupt request pending. |
| 0 | `TIM1_CCU` | r | Timer 1 commutation interrupt request pending. |

### SYSCFG_ITLINE14

Offset: `0xB8`. Reset: `0x0000 0000`. [RM0490 ch 9.1.18](../../stm32c0-ref-manual.pdf#page=208).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `TIM1_CC` | r | Timer 1 capture compare interrupt request pending. |

### SYSCFG_ITLINE15

Offset: `0xBC`. Reset: `0x0000 0000`. [RM0490 ch 9.1.19](../../stm32c0-ref-manual.pdf#page=209).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### SYSCFG_ITLINE16

Offset: `0xC0`. Reset: `0x0000 0000`. [RM0490 ch 9.1.20](../../stm32c0-ref-manual.pdf#page=209).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `TIM3` | r | Timer 3 interrupt request pending. |

### SYSCFG_ITLINE19

Offset: `0xCC`. Reset: `0x0000 0000`. [RM0490 ch 9.1.21](../../stm32c0-ref-manual.pdf#page=209).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `TIM14` | r | Timer 14 interrupt request pending. |

### SYSCFG_ITLINE20

Offset: `0xD0`. Reset: `0x0000 0000`. [RM0490 ch 9.1.22](../../stm32c0-ref-manual.pdf#page=210).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### SYSCFG_ITLINE21

Offset: `0xD4`. Reset: `0x0000 0000`. [RM0490 ch 9.1.23](../../stm32c0-ref-manual.pdf#page=210).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `TIM16` | r | Timer 16 interrupt request pending. |

### SYSCFG_ITLINE22

Offset: `0xD8`. Reset: `0x0000 0000`. [RM0490 ch 9.1.24](../../stm32c0-ref-manual.pdf#page=210).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `TIM17` | r | Timer 17 interrupt request pending. |

### SYSCFG_ITLINE23

Offset: `0xDC`. Reset: `0x0000 0000`. [RM0490 ch 9.1.25](../../stm32c0-ref-manual.pdf#page=211).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `I2C1` | r | I2C1 interrupt request pending, combined with EXTI line 23. |

### SYSCFG_ITLINE24

Offset: `0xE0`. Reset: `0x0000 0000`. [RM0490 ch 9.1.26](../../stm32c0-ref-manual.pdf#page=211).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### SYSCFG_ITLINE25

Offset: `0xE4`. Reset: `0x0000 0000`. [RM0490 ch 9.1.27](../../stm32c0-ref-manual.pdf#page=211).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `SPI1` | r | SPI1 interrupt request pending. |

### SYSCFG_ITLINE26

Offset: `0xE8`. Reset: `0x0000 0000`. [RM0490 ch 9.1.28](../../stm32c0-ref-manual.pdf#page=212).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### SYSCFG_ITLINE27

Offset: `0xEC`. Reset: `0x0000 0000`. [RM0490 ch 9.1.29](../../stm32c0-ref-manual.pdf#page=212).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `USART1` | r | USART1 interrupt request pending, combined with EXTI line 25. |

### SYSCFG_ITLINE28

Offset: `0xF0`. Reset: `0x0000 0000`. [RM0490 ch 9.1.30](../../stm32c0-ref-manual.pdf#page=212).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `USART2` | r | USART2 interrupt request pending (EXTI line 26). |

### SYSCFG_ITLINE29

Offset: `0xF4`. Reset: `0x0000 0000`. [RM0490 ch 9.1.31](../../stm32c0-ref-manual.pdf#page=213).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### SYSCFG_ITLINE30

Offset: `0xF8`. Reset: `0x0000 0000`. [RM0490 ch 9.1.32](../../stm32c0-ref-manual.pdf#page=213).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### SYSCFG_ITLINE31

Offset: `0xFC`. Reset: `0x0000 0000`. [RM0490 ch 9.1.33](../../stm32c0-ref-manual.pdf#page=214).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

[Reference index](../README.md)
