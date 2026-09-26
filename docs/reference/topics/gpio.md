# GPIO — register reference

Bases: GPIOA `0x50000000`, GPIOB `0x50000400`, GPIOC `0x50000800`, GPIOF
`0x50001400`. Port D is absent. Enable the port clock before configuration and
check [package pins and AF mappings](pins.md). Below, `y` is an implemented pin
number from 0 to 15; a register slot does not imply that pin is bonded.

The tables expand each pin field explicitly. Only implemented port bits and bonded
pins are usable; Port D is absent. Alternate-function numbers are in [pins](pins.md).

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [GPIOx_MODER](#gpiox_moder) | Select input, output, alternate-function or analog mode per pin. | ch 8.5.1 |
| [GPIOx_OTYPER](#gpiox_otyper) | Choose push-pull or open-drain output drivers. | ch 8.5.2 |
| [GPIOx_OSPEEDR](#gpiox_ospeedr) | Select output edge speed per pin. | ch 8.5.3 |
| [GPIOx_PUPDR](#gpiox_pupdr) | Configure pin pull-ups and pull-downs. | ch 8.5.4 |
| [GPIOx_IDR](#gpiox_idr) | Read sampled input levels. | ch 8.5.5 |
| [GPIOx_ODR](#gpiox_odr) | Read or write output latch states. | ch 8.5.6 |
| [GPIOx_BSRR](#gpiox_bsrr) | Atomically set or clear output latch bits. | ch 8.5.7 |
| [GPIOx_LCKR](#gpiox_lckr) | Lock selected pin configurations until reset. | ch 8.5.8 |
| [GPIOx_AFRL](#gpiox_afrl) | Select alternate functions for pins 0–7. | ch 8.5.9 |
| [GPIOx_AFRH](#gpiox_afrh) | Select alternate functions for pins 8–15. | ch 8.5.10 |
| [GPIOx_BRR](#gpiox_brr) | Atomically clear output latch bits. | ch 8.5.11 |

## Registers

### GPIOx_MODER

Offset: `0x00`. Reset: `0xEBFFFFFF for A; 0xFFFFFFFF for other ports`. [RM0490 ch 8.5.1](../../stm32c0-ref-manual.pdf#page=188).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `MODE15` | rw | Pin 15 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 29:28 | `MODE14` | rw | Pin 14 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 27:26 | `MODE13` | rw | Pin 13 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 25:24 | `MODE12` | rw | Pin 12 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 23:22 | `MODE11` | rw | Pin 11 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 21:20 | `MODE10` | rw | Pin 10 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 19:18 | `MODE9` | rw | Pin 9 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 17:16 | `MODE8` | rw | Pin 8 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 15:14 | `MODE7` | rw | Pin 7 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 13:12 | `MODE6` | rw | Pin 6 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 11:10 | `MODE5` | rw | Pin 5 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 9:8 | `MODE4` | rw | Pin 4 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 7:6 | `MODE3` | rw | Pin 3 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 5:4 | `MODE2` | rw | Pin 2 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 3:2 | `MODE1` | rw | Pin 1 mode: `00` input; `01` output; `10` alternate function; `11` analog. |
| 1:0 | `MODE0` | rw | Pin 0 mode: `00` input; `01` output; `10` alternate function; `11` analog. |

### GPIOx_OTYPER

Offset: `0x04`. Reset: `0x0000 0000`. [RM0490 ch 8.5.2](../../stm32c0-ref-manual.pdf#page=189).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `OT15` | rw | Pin 15 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 14 | `OT14` | rw | Pin 14 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 13 | `OT13` | rw | Pin 13 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 12 | `OT12` | rw | Pin 12 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 11 | `OT11` | rw | Pin 11 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 10 | `OT10` | rw | Pin 10 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 9 | `OT9` | rw | Pin 9 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 8 | `OT8` | rw | Pin 8 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 7 | `OT7` | rw | Pin 7 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 6 | `OT6` | rw | Pin 6 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 5 | `OT5` | rw | Pin 5 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 4 | `OT4` | rw | Pin 4 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 3 | `OT3` | rw | Pin 3 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 2 | `OT2` | rw | Pin 2 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 1 | `OT1` | rw | Pin 1 output type: `0` push-pull; `1` open-drain (a high output releases the line). |
| 0 | `OT0` | rw | Pin 0 output type: `0` push-pull; `1` open-drain (a high output releases the line). |

### GPIOx_OSPEEDR

Offset: `0x08`. Reset: `0x0C000000 for A; 0 for other ports`. [RM0490 ch 8.5.3](../../stm32c0-ref-manual.pdf#page=189).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `OSPEED15` | rw | Pin 15 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 29:28 | `OSPEED14` | rw | Pin 14 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 27:26 | `OSPEED13` | rw | Pin 13 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 25:24 | `OSPEED12` | rw | Pin 12 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 23:22 | `OSPEED11` | rw | Pin 11 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 21:20 | `OSPEED10` | rw | Pin 10 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 19:18 | `OSPEED9` | rw | Pin 9 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 17:16 | `OSPEED8` | rw | Pin 8 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 15:14 | `OSPEED7` | rw | Pin 7 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 13:12 | `OSPEED6` | rw | Pin 6 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 11:10 | `OSPEED5` | rw | Pin 5 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 9:8 | `OSPEED4` | rw | Pin 4 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 7:6 | `OSPEED3` | rw | Pin 3 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 5:4 | `OSPEED2` | rw | Pin 2 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 3:2 | `OSPEED1` | rw | Pin 1 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |
| 1:0 | `OSPEED0` | rw | Pin 0 edge speed: `00` very low; `01` low; `10` high; `11` very high. Check load/supply limits in the datasheet. |

### GPIOx_PUPDR

Offset: `0x0C`. Reset: `0x24000000 for A; 0 for other ports`. [RM0490 ch 8.5.4](../../stm32c0-ref-manual.pdf#page=189).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PUPD15` | rw | Pin 15 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 29:28 | `PUPD14` | rw | Pin 14 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 27:26 | `PUPD13` | rw | Pin 13 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 25:24 | `PUPD12` | rw | Pin 12 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 23:22 | `PUPD11` | rw | Pin 11 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 21:20 | `PUPD10` | rw | Pin 10 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 19:18 | `PUPD9` | rw | Pin 9 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 17:16 | `PUPD8` | rw | Pin 8 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 15:14 | `PUPD7` | rw | Pin 7 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 13:12 | `PUPD6` | rw | Pin 6 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 11:10 | `PUPD5` | rw | Pin 5 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 9:8 | `PUPD4` | rw | Pin 4 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 7:6 | `PUPD3` | rw | Pin 3 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 5:4 | `PUPD2` | rw | Pin 2 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 3:2 | `PUPD1` | rw | Pin 1 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |
| 1:0 | `PUPD0` | rw | Pin 0 pull: `00` none; `01` pull-up; `10` pull-down; `11` reserved. Do not enable a pull opposed by PWR settings. |

### GPIOx_IDR

Offset: `0x10`. Reset: `0x0000 XXXX`. [RM0490 ch 8.5.5](../../stm32c0-ref-manual.pdf#page=190).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `ID15` | r | Sampled input level of pin 15: `0` low; `1` high. |
| 14 | `ID14` | r | Sampled input level of pin 14: `0` low; `1` high. |
| 13 | `ID13` | r | Sampled input level of pin 13: `0` low; `1` high. |
| 12 | `ID12` | r | Sampled input level of pin 12: `0` low; `1` high. |
| 11 | `ID11` | r | Sampled input level of pin 11: `0` low; `1` high. |
| 10 | `ID10` | r | Sampled input level of pin 10: `0` low; `1` high. |
| 9 | `ID9` | r | Sampled input level of pin 9: `0` low; `1` high. |
| 8 | `ID8` | r | Sampled input level of pin 8: `0` low; `1` high. |
| 7 | `ID7` | r | Sampled input level of pin 7: `0` low; `1` high. |
| 6 | `ID6` | r | Sampled input level of pin 6: `0` low; `1` high. |
| 5 | `ID5` | r | Sampled input level of pin 5: `0` low; `1` high. |
| 4 | `ID4` | r | Sampled input level of pin 4: `0` low; `1` high. |
| 3 | `ID3` | r | Sampled input level of pin 3: `0` low; `1` high. |
| 2 | `ID2` | r | Sampled input level of pin 2: `0` low; `1` high. |
| 1 | `ID1` | r | Sampled input level of pin 1: `0` low; `1` high. |
| 0 | `ID0` | r | Sampled input level of pin 0: `0` low; `1` high. |

### GPIOx_ODR

Offset: `0x14`. Reset: `0x0000 0000`. [RM0490 ch 8.5.6](../../stm32c0-ref-manual.pdf#page=190).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `OD15` | rw | Output latch for pin 15: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 14 | `OD14` | rw | Output latch for pin 14: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 13 | `OD13` | rw | Output latch for pin 13: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 12 | `OD12` | rw | Output latch for pin 12: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 11 | `OD11` | rw | Output latch for pin 11: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 10 | `OD10` | rw | Output latch for pin 10: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 9 | `OD9` | rw | Output latch for pin 9: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 8 | `OD8` | rw | Output latch for pin 8: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 7 | `OD7` | rw | Output latch for pin 7: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 6 | `OD6` | rw | Output latch for pin 6: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 5 | `OD5` | rw | Output latch for pin 5: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 4 | `OD4` | rw | Output latch for pin 4: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 3 | `OD3` | rw | Output latch for pin 3: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 2 | `OD2` | rw | Output latch for pin 2: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 1 | `OD1` | rw | Output latch for pin 1: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |
| 0 | `OD0` | rw | Output latch for pin 0: `0` low; `1` high/released for open-drain. BSRR/BRR provide atomic changes. |

### GPIOx_BSRR

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 8.5.7](../../stm32c0-ref-manual.pdf#page=191).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `BR15` | w | Write 1 to clear ODR15; 0 leaves it unchanged. Reads return zero. |
| 30 | `BR14` | w | Write 1 to clear ODR14; 0 leaves it unchanged. Reads return zero. |
| 29 | `BR13` | w | Write 1 to clear ODR13; 0 leaves it unchanged. Reads return zero. |
| 28 | `BR12` | w | Write 1 to clear ODR12; 0 leaves it unchanged. Reads return zero. |
| 27 | `BR11` | w | Write 1 to clear ODR11; 0 leaves it unchanged. Reads return zero. |
| 26 | `BR10` | w | Write 1 to clear ODR10; 0 leaves it unchanged. Reads return zero. |
| 25 | `BR9` | w | Write 1 to clear ODR9; 0 leaves it unchanged. Reads return zero. |
| 24 | `BR8` | w | Write 1 to clear ODR8; 0 leaves it unchanged. Reads return zero. |
| 23 | `BR7` | w | Write 1 to clear ODR7; 0 leaves it unchanged. Reads return zero. |
| 22 | `BR6` | w | Write 1 to clear ODR6; 0 leaves it unchanged. Reads return zero. |
| 21 | `BR5` | w | Write 1 to clear ODR5; 0 leaves it unchanged. Reads return zero. |
| 20 | `BR4` | w | Write 1 to clear ODR4; 0 leaves it unchanged. Reads return zero. |
| 19 | `BR3` | w | Write 1 to clear ODR3; 0 leaves it unchanged. Reads return zero. |
| 18 | `BR2` | w | Write 1 to clear ODR2; 0 leaves it unchanged. Reads return zero. |
| 17 | `BR1` | w | Write 1 to clear ODR1; 0 leaves it unchanged. Reads return zero. |
| 16 | `BR0` | w | Write 1 to clear ODR0; 0 leaves it unchanged. Reads return zero. |
| 15 | `BS15` | w | Write 1 to set ODR15; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 14 | `BS14` | w | Write 1 to set ODR14; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 13 | `BS13` | w | Write 1 to set ODR13; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 12 | `BS12` | w | Write 1 to set ODR12; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 11 | `BS11` | w | Write 1 to set ODR11; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 10 | `BS10` | w | Write 1 to set ODR10; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 9 | `BS9` | w | Write 1 to set ODR9; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 8 | `BS8` | w | Write 1 to set ODR8; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 7 | `BS7` | w | Write 1 to set ODR7; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 6 | `BS6` | w | Write 1 to set ODR6; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 5 | `BS5` | w | Write 1 to set ODR5; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 4 | `BS4` | w | Write 1 to set ODR4; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 3 | `BS3` | w | Write 1 to set ODR3; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 2 | `BS2` | w | Write 1 to set ODR2; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 1 | `BS1` | w | Write 1 to set ODR1; 0 leaves it unchanged. If set and clear are requested together, set wins. |
| 0 | `BS0` | w | Write 1 to set ODR0; 0 leaves it unchanged. If set and clear are requested together, set wins. |

### GPIOx_LCKR

Offset: `0x1C`. Reset: `0x0000 0000`. [RM0490 ch 8.5.8](../../stm32c0-ref-manual.pdf#page=191).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | `LCKK` | rw | Lock handshake: write selected LCK bits with LCKK = 1, then 0, then 1; read LCKR once to activate and again to confirm LCKK = 1. Use word accesses and keep the LCK mask unchanged. The lock survives until MCU/peripheral reset. |
| 15 | `LCK15` | rw | Include pin 15 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 14 | `LCK14` | rw | Include pin 14 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 13 | `LCK13` | rw | Include pin 13 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 12 | `LCK12` | rw | Include pin 12 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 11 | `LCK11` | rw | Include pin 11 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 10 | `LCK10` | rw | Include pin 10 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 9 | `LCK9` | rw | Include pin 9 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 8 | `LCK8` | rw | Include pin 8 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 7 | `LCK7` | rw | Include pin 7 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 6 | `LCK6` | rw | Include pin 6 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 5 | `LCK5` | rw | Include pin 5 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 4 | `LCK4` | rw | Include pin 4 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 3 | `LCK3` | rw | Include pin 3 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 2 | `LCK2` | rw | Include pin 2 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 1 | `LCK1` | rw | Include pin 1 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |
| 0 | `LCK0` | rw | Include pin 0 in the configuration lock by setting this bit before the LCKK handshake. Locked settings remain fixed until reset. |

### GPIOx_AFRL

Offset: `0x20`. Reset: `0x0000 0000`. [RM0490 ch 8.5.9](../../stm32c0-ref-manual.pdf#page=192).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | `AFSEL7` | rw | Alternate function of pin 7: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 27:24 | `AFSEL6` | rw | Alternate function of pin 6: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 23:20 | `AFSEL5` | rw | Alternate function of pin 5: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 19:16 | `AFSEL4` | rw | Alternate function of pin 4: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 15:12 | `AFSEL3` | rw | Alternate function of pin 3: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 11:8 | `AFSEL2` | rw | Alternate function of pin 2: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 7:4 | `AFSEL1` | rw | Alternate function of pin 1: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 3:0 | `AFSEL0` | rw | Alternate function of pin 0: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |

### GPIOx_AFRH

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 8.5.10](../../stm32c0-ref-manual.pdf#page=193).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | `AFSEL15` | rw | Alternate function of pin 15: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 27:24 | `AFSEL14` | rw | Alternate function of pin 14: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 23:20 | `AFSEL13` | rw | Alternate function of pin 13: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 19:16 | `AFSEL12` | rw | Alternate function of pin 12: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 15:12 | `AFSEL11` | rw | Alternate function of pin 11: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 11:8 | `AFSEL10` | rw | Alternate function of pin 10: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 7:4 | `AFSEL9` | rw | Alternate function of pin 9: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |
| 3:0 | `AFSEL8` | rw | Alternate function of pin 8: values 0–15 select AF0–AF15. Use only assignments available on that pin; MODER must select alternate-function mode. |

### GPIOx_BRR

Offset: `0x28`. Reset: `0x0000 0000`. [RM0490 ch 8.5.11](../../stm32c0-ref-manual.pdf#page=194).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `BR15` | w | Write `1` to clear pin 15 output latch; `0` has no effect. Reads return zero. |
| 14 | `BR14` | w | Write `1` to clear pin 14 output latch; `0` has no effect. Reads return zero. |
| 13 | `BR13` | w | Write `1` to clear pin 13 output latch; `0` has no effect. Reads return zero. |
| 12 | `BR12` | w | Write `1` to clear pin 12 output latch; `0` has no effect. Reads return zero. |
| 11 | `BR11` | w | Write `1` to clear pin 11 output latch; `0` has no effect. Reads return zero. |
| 10 | `BR10` | w | Write `1` to clear pin 10 output latch; `0` has no effect. Reads return zero. |
| 9 | `BR9` | w | Write `1` to clear pin 9 output latch; `0` has no effect. Reads return zero. |
| 8 | `BR8` | w | Write `1` to clear pin 8 output latch; `0` has no effect. Reads return zero. |
| 7 | `BR7` | w | Write `1` to clear pin 7 output latch; `0` has no effect. Reads return zero. |
| 6 | `BR6` | w | Write `1` to clear pin 6 output latch; `0` has no effect. Reads return zero. |
| 5 | `BR5` | w | Write `1` to clear pin 5 output latch; `0` has no effect. Reads return zero. |
| 4 | `BR4` | w | Write `1` to clear pin 4 output latch; `0` has no effect. Reads return zero. |
| 3 | `BR3` | w | Write `1` to clear pin 3 output latch; `0` has no effect. Reads return zero. |
| 2 | `BR2` | w | Write `1` to clear pin 2 output latch; `0` has no effect. Reads return zero. |
| 1 | `BR1` | w | Write `1` to clear pin 1 output latch; `0` has no effect. Reads return zero. |
| 0 | `BR0` | w | Write `1` to clear pin 0 output latch; `0` has no effect. Reads return zero. |

[Reference index](../README.md)
