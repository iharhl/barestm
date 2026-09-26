# Device identity and calibration

Factory data are read-only and device-specific. UID is three separate words; size,
package and calibration values are halfwords. Addresses below are absolute, not
offsets from a peripheral base. See [ADC](adc.md) for measurement controls.

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [UID word 0](#uid-word-0) | Read the die's wafer coordinates, part of its unique identifier. | ch 31.1 |
| [UID word 1](#uid-word-1) | Read the wafer number and lower lot-number bytes. | ch 31.1 |
| [UID word 2](#uid-word-2) | Read the remaining lot-number bytes. | ch 31.1 |
| [FSIZER](#fsizer--flash-size) | Read the factory-programmed Flash capacity. | ch 31.2 |
| [PCKR](#pckr--package-identification) | Identify the package using C011-specific encodings. | ch 31.3 |
| [TS_CAL1](#ts_cal1--temperature-calibration) | Read the factory temperature-sensor calibration sample. | ch 3.14 |
| [VREFINT_CAL](#vrefint_cal--internal-reference-calibration) | Read the factory internal-reference calibration sample. | ch 3.14 |

## Registers

### UID word 0

Address: `0x1FFF7550`. Reset: factory-programmed. [RM0490 ch 31.1](../../stm32c0-ref-manual.pdf#page=1015).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `UID[31:0]` | r | X/Y coordinates of the die on its wafer; part of the factory-programmed 96-bit identifier. |

### UID word 1

Address: `0x1FFF7554`. Reset: factory-programmed. [RM0490 ch 31.1](../../stm32c0-ref-manual.pdf#page=1015).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | `UID[63:40]` | r | Low 24 bits of the ASCII lot number (LOT_NUM[23:0]). |
| 7:0 | `UID[39:32]` | r | Unsigned 8-bit wafer number (WAF_NUM). |

### UID word 2

Address: `0x1FFF7558`. Reset: factory-programmed. [RM0490 ch 31.1](../../stm32c0-ref-manual.pdf#page=1016).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `UID[95:64]` | r | Upper 32 bits of the ASCII lot number (LOT_NUM[55:24]). |

### FSIZER — Flash size

Address: `0x1FFF75A0`. Width: 16 bits. [RM0490 ch 31.2](../../stm32c0-ref-manual.pdf#page=1016).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `FLASH_SIZE` | r | Flash capacity in KiB. C011F6 has 32 KiB, encoded as 0x0020; the value is programmed at manufacture. |

### PCKR — package identification

Address: `0x1FFF7500`. Width: 16 bits. [RM0490 ch 31.3](../../stm32c0-ref-manual.pdf#page=1016).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:4 | Reserved | — | Reserved; preserve the reset value. |
| 3:0 | `PKG` | r | C011 encoding: `0001` SO8; `0010` WLCSP12; `0011` UFQFPN20; `0100` TSSOP20. All other values reserved. Other C0 parts use different package encodings. |

### TS_CAL1 — temperature calibration

Address: `0x1FFF7568`. Width: 16 bits. [DS13866 ch 3.14](../../stm32c011f6.pdf#page=20).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `TS_CAL1` | r | Factory ADC measurement of the temperature sensor at 30 °C ±5 °C, VDDA = VREF+ = 3.0 V ±10 mV. Account for the actual reference voltage in temperature calculations. |

### VREFINT_CAL — internal reference calibration

Address: `0x1FFF756A`. Width: 16 bits. [DS13866 ch 3.14](../../stm32c011f6.pdf#page=20).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `VREFINT_CAL` | r | Factory ADC measurement of VREFINT at 30 °C ±5 °C and VDDA = VREF+ = 3.0 V ±10 mV. Use it to compensate for actual VDDA; do not substitute a fixed reset constant. |

[Reference index](../README.md)
