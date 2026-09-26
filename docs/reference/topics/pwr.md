# Power control — register reference

Base: `0x40007000`. Configure the device mode here and select deep sleep through
[SCB](scb.md). C011 has no Port D or VDDIO2/PVM: `PWR_PUCRD`, `PWR_PDCRD` and
`PWR_CR2` are shown as reserved (RM0490 ch 5.4.2, 5.4.14–15). Use only wake pins available
on the actual package. C011F6 provides WKUP1–4; family WKUP5/6 controls do not apply.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [PWR_CR1](#pwr_cr1) | Select deep-sleep mode and Flash power-down behavior. | ch 5.4.1 |
| [PWR_CR2](#pwr_cr2) | Reserved on C011; retained to show the family register layout. | ch 5.4.2 |
| [PWR_CR3](#pwr_cr3) | Enable wakeup sources and retained pin pulls. | ch 5.4.3 |
| [PWR_CR4](#pwr_cr4) | Select wakeup-pin polarities. | ch 5.4.4 |
| [PWR_SR1](#pwr_sr1) | Read wakeup and Standby status. | ch 5.4.5 |
| [PWR_SR2](#pwr_sr2) | Check Flash readiness after power-down. | ch 5.4.6 |
| [PWR_SCR](#pwr_scr) | Clear wakeup and Standby flags. | ch 5.4.7 |
| [PWR_PUCRA](#pwr_pucra) | Configure retained pull-ups on implemented Port A pins. | ch 5.4.8 |
| [PWR_PDCRA](#pwr_pdcra) | Configure retained pull-downs on implemented Port A pins. | ch 5.4.9 |
| [PWR_PUCRB](#pwr_pucrb) | Configure retained pull-ups on implemented Port B pins. | ch 5.4.10 |
| [PWR_PDCRB](#pwr_pdcrb) | Configure retained pull-downs on implemented Port B pins. | ch 5.4.11 |
| [PWR_PUCRC](#pwr_pucrc) | Configure retained pull-ups on implemented Port C pins. | ch 5.4.12 |
| [PWR_PDCRC](#pwr_pdcrc) | Configure retained pull-downs on implemented Port C pins. | ch 5.4.13 |
| [PWR_PUCRD](#pwr_pucrd) | Reserved on C011; retained to show the family register layout. | ch 5.4.14 |
| [PWR_PDCRD](#pwr_pdcrd) | Reserved on C011; retained to show the family register layout. | ch 5.4.15 |
| [PWR_PUCRF](#pwr_pucrf) | Configure retained pull-ups on implemented Port F pins. | ch 5.4.16 |
| [PWR_PDCRF](#pwr_pdcrf) | Configure retained pull-downs on implemented Port F pins. | ch 5.4.17 |
| [PWR_BKPxR](#pwr_bkpxr) | Store retained backup data. | ch 5.4.18 |

## Registers

### PWR_CR1

Offset: `0x00`. Reset: `0x0000 0208`. [RM0490 ch 5.4.1](../../stm32c0-ref-manual.pdf#page=102).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | `FPD_SLP` | rw | Flash memory powered down during Sleep mode.<br>`0`: Flash memory idle<br>`1`: Flash memory powered down<br>This bit determines whether the flash memory is put in power-down mode or remains in idle mode when the device enters Sleep mode. |
| 4 | Reserved | — | Reserved; preserve the reset value. |
| 3 | `FPD_STOP` | rw | Flash memory powered down during Stop mode.<br>`0`: Flash memory idle<br>`1`: Flash memory powered down<br>This bit determines whether the flash memory is put in power-down mode or remains in idle mode when the device enters Stop mode. |
| 2:0 | `LPMS` | rw | Low-power mode selection.<br>`000`: Stop mode<br>`001`: Reserved<br>`010`: Reserved<br>`011`: Standby mode<br>`1XX`: Shutdown mode<br>These bits select the low-power mode entered when CPU enters deepsleep mode. |

### PWR_CR2

Offset: `0x04`. Reset: `0x0000 0100`. [RM0490 ch 5.4.2](../../stm32c0-ref-manual.pdf#page=103).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### PWR_CR3

Offset: `0x08`. Reset: `0x0000 8000`. [RM0490 ch 5.4.3](../../stm32c0-ref-manual.pdf#page=104).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `EIWUL` | rw | Enable internal wake-up line.<br>`0`: Disable<br>`1`: Enable<br>When set, a rising edge on the internal wake-up line triggers a wake-up event. |
| 14:11 | Reserved | — | Reserved; preserve the reset value. |
| 10 | `APC` | rw | Apply pull-up and pull-down configuration.<br>`0`: Not applied<br>`1`: Applied<br>This bit determines whether the I/O pull-up and pull-down configurations defined in the PWR_PUCRx and PWR_PDCRx registers are applied. |
| 9:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | Reserved | — | Reserved on C011 (family field `EWUP6`); preserve the reset value. |
| 4 | Reserved | — | Reserved on C011 (family field `EWUP5`); preserve the reset value. |
| 3 | `EWUP4` | rw | Enable WKUP4 wake-up pin.<br>When this bit is set, the WKUP4 external wake-up pin is enabled and triggers a wake-up event when a rising or a falling edge occurs. |
| 2 | `EWUP3` | rw | Enable WKUP3 wake-up pin.<br>When this bit is set, the WKUP3 external wake-up pin is enabled and triggers a wake-up event when a rising or a falling edge occurs. |
| 1 | `EWUP2` | rw | Enable WKUP2 wake-up pin.<br>When this bit is set, the WKUP2 external wake-up pin is enabled and triggers a wake-up event when a rising or a falling edge occurs. |
| 0 | `EWUP1` | rw | Enable WKUP1 wake-up pin.<br>When this bit is set, the WKUP1 external wake-up pin is enabled and triggers a wake-up event when a rising or a falling edge occurs. |

### PWR_CR4

Offset: `0x0C`. Reset: `0x0000 0000`. [RM0490 ch 5.4.4](../../stm32c0-ref-manual.pdf#page=105).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | Reserved | — | Reserved on C011 (family field `WP6`); preserve the reset value. |
| 4 | Reserved | — | Reserved on C011 (family field `WP5`); preserve the reset value. |
| 3 | `WP4` | rw | WKUP4 wake-up pin polarity.<br>`0`: High level or rising edge<br>`1`: Low level or falling edge<br>WKUP4 external wake-up signal polarity (level or edge) to generate wake-up condition: |
| 2 | `WP3` | rw | WKUP3 wake-up pin polarity.<br>`0`: High level or rising edge<br>`1`: Low level or falling edge<br>WKUP3 external wake-up signal polarity (level or edge) to generate wake-up condition: |
| 1 | `WP2` | rw | WKUP2 wake-up pin polarity.<br>`0`: High level or rising edge<br>`1`: Low level or falling edge<br>WKUP2 external wake-up signal polarity (level or edge) to generate wake-up condition: |
| 0 | `WP1` | rw | WKUP1 wake-up pin polarity.<br>`0`: High level or rising edge<br>`1`: Low level or falling edge<br>WKUP1 external wake-up signal polarity (level or edge) to generate wake-up condition: |

### PWR_SR1

Offset: `0x10`. Reset: `0x0000 0000`. [RM0490 ch 5.4.5](../../stm32c0-ref-manual.pdf#page=106).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `WUFI` | r | Wake-up flag internal.<br>It is cleared when all internal wake-up sources are cleared. |
| 14:9 | Reserved | — | Reserved; preserve the reset value. |
| 8 | `SBF` | r | Standby flag.<br>`0`: The device did not enter Standby mode<br>`1`: The device entered Standby mode<br>Set by hardware when the device enters Standby mode and is cleared by setting the CSBF bit in the PWR_SCR register, or by a power-on reset. It is not cleared by the system reset. |
| 7:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | Reserved | — | Reserved on C011 (family field `WUF6`); preserve the reset value. |
| 4 | Reserved | — | Reserved on C011 (family field `WUF5`); preserve the reset value. |
| 3 | `WUF4` | r | Wake-up flag 4.<br>It is cleared by setting the CWUF4 bit of the PWR_SCR register. |
| 2 | `WUF3` | r | Wake-up flag 3.<br>It is cleared by setting the CWUF3 bit of the PWR_SCR register. |
| 1 | `WUF2` | r | Wake-up flag 2.<br>It is cleared by setting the CWUF2 bit of the PWR_SCR register. |
| 0 | `WUF1` | r | Wake-up flag 1.<br>It is cleared by setting the CWUF1 bit of the PWR_SCR register. |

### PWR_SR2

Offset: `0x14`. Reset: `0x0000 0000`. [RM0490 ch 5.4.6](../../stm32c0-ref-manual.pdf#page=107).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | Reserved | — | Reserved on C011 (family field `PVM_VDDIO2_OUT`); preserve the reset value. |
| 12:8 | Reserved | — | Reserved; preserve the reset value. |
| 7 | `FLASH_RDY` | r | Flash ready flag.<br>`0`: Flash memory in power-down<br>`1`: Flash memory ready to be accessed<br>Set by hardware to indicate when the flash memory is ready to be accessed after wake-up from power-down. If the system boots from SRAM, the user application must wait till FLASH_RDY bit is set, prior to jumping to flash memory. |
| 6:0 | Reserved | — | Reserved; preserve the reset value. |

### PWR_SCR

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 5.4.7](../../stm32c0-ref-manual.pdf#page=108).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:9 | Reserved | — | Reserved; preserve the reset value. |
| 8 | `CSBF` | w | Clear standby flag.<br>Setting this bit clears the SBF flag in the PWR_SR1 register. |
| 7:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | Reserved | — | Reserved on C011 (family field `CWUF6`); preserve the reset value. |
| 4 | Reserved | — | Reserved on C011 (family field `CWUF5`); preserve the reset value. |
| 3 | `CWUF4` | w | Clear wake-up flag 4.<br>Setting this bit clears the WUF4 flag in the PWR_SR1 register. |
| 2 | `CWUF3` | w | Clear wake-up flag 3.<br>Setting this bit clears the WUF3 flag in the PWR_SR1 register. |
| 1 | `CWUF2` | w | Clear wake-up flag 2.<br>Setting this bit clears the WUF2 flag in the PWR_SR1 register. |
| 0 | `CWUF1` | w | Clear wake-up flag 1.<br>Setting this bit clears the WUF1 flag in the PWR_SR1 register. |

### PWR_PUCRA

Offset: `0x20`. Reset: `0x0000 0000`. [RM0490 ch 5.4.8](../../stm32c0-ref-manual.pdf#page=109).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on this C011 port; preserve the reset value. |
| 15 | `PU15` | rw | PA15: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 14 | `PU14` | rw | PA14: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 13 | `PU13` | rw | PA13: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 12 | `PU12` | rw | PA12: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 11 | `PU11` | rw | PA11: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 10 | `PU10` | rw | PA10: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 9 | `PU9` | rw | PA9: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 8 | `PU8` | rw | PA8: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 7 | `PU7` | rw | PA7: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 6 | `PU6` | rw | PA6: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 5 | `PU5` | rw | PA5: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 4 | `PU4` | rw | PA4: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 3 | `PU3` | rw | PA3: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 2 | `PU2` | rw | PA2: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 1 | `PU1` | rw | PA1: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 0 | `PU0` | rw | PA0: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |

### PWR_PDCRA

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 5.4.9](../../stm32c0-ref-manual.pdf#page=109).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on this C011 port; preserve the reset value. |
| 15 | `PD15` | rw | PA15: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 14 | `PD14` | rw | PA14: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 13 | `PD13` | rw | PA13: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 12 | `PD12` | rw | PA12: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 11 | `PD11` | rw | PA11: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 10 | `PD10` | rw | PA10: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 9 | `PD9` | rw | PA9: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 8 | `PD8` | rw | PA8: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 7 | `PD7` | rw | PA7: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 6 | `PD6` | rw | PA6: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 5 | `PD5` | rw | PA5: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 4 | `PD4` | rw | PA4: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 3 | `PD3` | rw | PA3: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 2 | `PD2` | rw | PA2: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 1 | `PD1` | rw | PA1: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 0 | `PD0` | rw | PA0: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |

### PWR_PUCRB

Offset: `0x28`. Reset: `0x0000 0000`. [RM0490 ch 5.4.10](../../stm32c0-ref-manual.pdf#page=110).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | Reserved | — | Reserved on this C011 port; preserve the reset value. |
| 7 | `PU7` | rw | PB7: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 6 | `PU6` | rw | PB6: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 5:0 | Reserved | — | Reserved on this C011 port; preserve the reset value. |

### PWR_PDCRB

Offset: `0x2C`. Reset: `0x0000 0000`. [RM0490 ch 5.4.11](../../stm32c0-ref-manual.pdf#page=110).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | Reserved | — | Reserved on this C011 port; preserve the reset value. |
| 7 | `PD7` | rw | PB7: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 6 | `PD6` | rw | PB6: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 5:0 | Reserved | — | Reserved on this C011 port; preserve the reset value. |

### PWR_PUCRC

Offset: `0x30`. Reset: `0x0000 0000`. [RM0490 ch 5.4.12](../../stm32c0-ref-manual.pdf#page=111).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on this C011 port; preserve the reset value. |
| 15 | `PU15` | rw | PC15: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 14 | `PU14` | rw | PC14: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 13:0 | Reserved | — | Reserved on this C011 port; preserve the reset value. |

### PWR_PDCRC

Offset: `0x34`. Reset: `0x0000 0000`. [RM0490 ch 5.4.13](../../stm32c0-ref-manual.pdf#page=111).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on this C011 port; preserve the reset value. |
| 15 | `PD15` | rw | PC15: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 14 | `PD14` | rw | PC14: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 13:0 | Reserved | — | Reserved on this C011 port; preserve the reset value. |

### PWR_PUCRD

Offset: `0x38`. Reset: `0x0000 0000`. [RM0490 ch 5.4.14](../../stm32c0-ref-manual.pdf#page=112).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### PWR_PDCRD

Offset: `0x3C`. Reset: `0x0000 0000`. [RM0490 ch 5.4.15](../../stm32c0-ref-manual.pdf#page=113).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### PWR_PUCRF

Offset: `0x48`. Reset: `0x0000 0000`. [RM0490 ch 5.4.16](../../stm32c0-ref-manual.pdf#page=114).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:3 | Reserved | — | Reserved on this C011 port; preserve the reset value. |
| 2 | `PU2` | rw | PF2: 0 disables the retained pull; 1 requests a pull-up while CR3.APC = 1. The matching pull-down bit must be clear. Do not enable an opposing GPIO pull. |
| 1:0 | Reserved | — | Reserved on this C011 port; preserve the reset value. |

### PWR_PDCRF

Offset: `0x4C`. Reset: `0x0000 0000`. [RM0490 ch 5.4.17](../../stm32c0-ref-manual.pdf#page=114).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:3 | Reserved | — | Reserved on this C011 port; preserve the reset value. |
| 2 | `PD2` | rw | PF2: 0 disables the retained pull; 1 requests a pull-down while CR3.APC = 1. Do not enable an opposing GPIO pull. |
| 1:0 | Reserved | — | Reserved on this C011 port; preserve the reset value. |

### PWR_BKPxR

Offset: `0x070 + 0x04 * x, (x = 0 to 3)`. Reset: `0x0000 0000`. [RM0490 ch 5.4.18](../../stm32c0-ref-manual.pdf#page=115).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `BKP` | rw | Backup bitfield.<br>This bitfield retains information when the device is in Standby. |

[Reference index](../README.md)
