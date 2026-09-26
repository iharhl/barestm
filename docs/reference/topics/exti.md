# EXTI — register reference

Base: `0x40021800`. GPIO interrupts use EXTI lines 0–15, one line per pin
number. Choose the port, enable the relevant edge, unmask the interrupt and enable
its [NVIC IRQ](device-interrupts.md). GPIO and implemented internal lines are included below. Registers belonging only
to other C0 devices are explicitly reserved.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [EXTI_RTSR1](#exti_rtsr1) | Enable rising-edge detection on GPIO EXTI lines. | ch 14.5.1 |
| [EXTI_FTSR1](#exti_ftsr1) | Enable falling-edge detection on GPIO EXTI lines. | ch 14.5.2 |
| [EXTI_SWIER1](#exti_swier1) | Generate software EXTI events. | ch 14.5.3 |
| [EXTI_RPR1](#exti_rpr1) | Read and clear rising-edge pending flags. | ch 14.5.4 |
| [EXTI_FPR1](#exti_fpr1) | Read and clear falling-edge pending flags. | ch 14.5.5 |
| [EXTI_RTSR2](#exti_rtsr2) | Reserved on C011; retained to show the family register layout. | ch 14.5.6 |
| [EXTI_FTSR2](#exti_ftsr2) | Reserved on C011; retained to show the family register layout. | ch 14.5.7 |
| [EXTI_SWIER2](#exti_swier2) | Reserved on C011; retained to show the family register layout. | ch 14.5.8 |
| [EXTI_RPR2](#exti_rpr2) | Reserved on C011; retained to show the family register layout. | ch 14.5.9 |
| [EXTI_FPR2](#exti_fpr2) | Reserved on C011; retained to show the family register layout. | ch 14.5.10 |
| [EXTI_EXTICR1](#exti_exticr1) | Choose GPIO ports for EXTI lines 0–3. | ch 14.5.11 |
| [EXTI_EXTICR2](#exti_exticr2) | Choose GPIO ports for EXTI lines 4–7. | ch 14.5.11 |
| [EXTI_EXTICR3](#exti_exticr3) | Choose GPIO ports for EXTI lines 8–11. | ch 14.5.11 |
| [EXTI_EXTICR4](#exti_exticr4) | Choose GPIO ports for EXTI lines 12–15. | ch 14.5.11 |
| [EXTI_IMR1](#exti_imr1) | Mask or unmask EXTI interrupt requests. | ch 14.5.12 |
| [EXTI_EMR1](#exti_emr1) | Mask or unmask EXTI wakeup events. | ch 14.5.13 |
| [EXTI_IMR2](#exti_imr2) | Reserved on C011; retained to show the family register layout. | ch 14.5.14 |
| [EXTI_EMR2](#exti_emr2) | Reserved on C011; retained to show the family register layout. | ch 14.5.15 |

## Registers

### EXTI_RTSR1

Offset: `0x000`. Reset: `0x0000 0000`. [RM0490 ch 14.5.1](../../stm32c0-ref-manual.pdf#page=268).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `RT15` | rw | Line 15 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 14 | `RT14` | rw | Line 14 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 13 | `RT13` | rw | Line 13 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 12 | `RT12` | rw | Line 12 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 11 | `RT11` | rw | Line 11 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 10 | `RT10` | rw | Line 10 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 9 | `RT9` | rw | Line 9 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 8 | `RT8` | rw | Line 8 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 7 | `RT7` | rw | Line 7 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 6 | `RT6` | rw | Line 6 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 5 | `RT5` | rw | Line 5 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 4 | `RT4` | rw | Line 4 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 3 | `RT3` | rw | Line 3 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 2 | `RT2` | rw | Line 2 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 1 | `RT1` | rw | Line 1 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |
| 0 | `RT0` | rw | Line 0 rising-edge trigger: 0 disabled; 1 enabled. Falling-edge selection is independent. |

### EXTI_FTSR1

Offset: `0x004`. Reset: `0x0000 0000`. [RM0490 ch 14.5.2](../../stm32c0-ref-manual.pdf#page=269).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `FT15` | rw | Line 15 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 14 | `FT14` | rw | Line 14 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 13 | `FT13` | rw | Line 13 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 12 | `FT12` | rw | Line 12 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 11 | `FT11` | rw | Line 11 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 10 | `FT10` | rw | Line 10 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 9 | `FT9` | rw | Line 9 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 8 | `FT8` | rw | Line 8 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 7 | `FT7` | rw | Line 7 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 6 | `FT6` | rw | Line 6 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 5 | `FT5` | rw | Line 5 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 4 | `FT4` | rw | Line 4 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 3 | `FT3` | rw | Line 3 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 2 | `FT2` | rw | Line 2 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 1 | `FT1` | rw | Line 1 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |
| 0 | `FT0` | rw | Line 0 falling-edge trigger: 0 disabled; 1 enabled. Rising-edge selection is independent. |

### EXTI_SWIER1

Offset: `0x008`. Reset: `0x0000 0000`. [RM0490 ch 14.5.3](../../stm32c0-ref-manual.pdf#page=269).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `SWI15` | rw | Write 1 to generate a software rising event on line 15, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 14 | `SWI14` | rw | Write 1 to generate a software rising event on line 14, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 13 | `SWI13` | rw | Write 1 to generate a software rising event on line 13, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 12 | `SWI12` | rw | Write 1 to generate a software rising event on line 12, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 11 | `SWI11` | rw | Write 1 to generate a software rising event on line 11, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 10 | `SWI10` | rw | Write 1 to generate a software rising event on line 10, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 9 | `SWI9` | rw | Write 1 to generate a software rising event on line 9, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 8 | `SWI8` | rw | Write 1 to generate a software rising event on line 8, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 7 | `SWI7` | rw | Write 1 to generate a software rising event on line 7, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 6 | `SWI6` | rw | Write 1 to generate a software rising event on line 6, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 5 | `SWI5` | rw | Write 1 to generate a software rising event on line 5, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 4 | `SWI4` | rw | Write 1 to generate a software rising event on line 4, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 3 | `SWI3` | rw | Write 1 to generate a software rising event on line 3, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 2 | `SWI2` | rw | Write 1 to generate a software rising event on line 2, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 1 | `SWI1` | rw | Write 1 to generate a software rising event on line 1, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |
| 0 | `SWI0` | rw | Write 1 to generate a software rising event on line 0, independent of edge selection; 0 has no effect. Hardware clears the request; reads return 0. |

### EXTI_RPR1

Offset: `0x00C`. Reset: `0x0000 0000`. [RM0490 ch 14.5.4](../../stm32c0-ref-manual.pdf#page=270).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `RPIF15` | rc_w1 | Rising-edge pending flag for line 15: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 14 | `RPIF14` | rc_w1 | Rising-edge pending flag for line 14: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 13 | `RPIF13` | rc_w1 | Rising-edge pending flag for line 13: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 12 | `RPIF12` | rc_w1 | Rising-edge pending flag for line 12: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 11 | `RPIF11` | rc_w1 | Rising-edge pending flag for line 11: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 10 | `RPIF10` | rc_w1 | Rising-edge pending flag for line 10: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 9 | `RPIF9` | rc_w1 | Rising-edge pending flag for line 9: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 8 | `RPIF8` | rc_w1 | Rising-edge pending flag for line 8: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 7 | `RPIF7` | rc_w1 | Rising-edge pending flag for line 7: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 6 | `RPIF6` | rc_w1 | Rising-edge pending flag for line 6: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 5 | `RPIF5` | rc_w1 | Rising-edge pending flag for line 5: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 4 | `RPIF4` | rc_w1 | Rising-edge pending flag for line 4: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 3 | `RPIF3` | rc_w1 | Rising-edge pending flag for line 3: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 2 | `RPIF2` | rc_w1 | Rising-edge pending flag for line 2: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 1 | `RPIF1` | rc_w1 | Rising-edge pending flag for line 1: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |
| 0 | `RPIF0` | rc_w1 | Rising-edge pending flag for line 0: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding falling flag is independent. |

### EXTI_FPR1

Offset: `0x010`. Reset: `0x0000 0000`. [RM0490 ch 14.5.5](../../stm32c0-ref-manual.pdf#page=270).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `FPIF15` | rc_w1 | Falling-edge pending flag for line 15: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 14 | `FPIF14` | rc_w1 | Falling-edge pending flag for line 14: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 13 | `FPIF13` | rc_w1 | Falling-edge pending flag for line 13: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 12 | `FPIF12` | rc_w1 | Falling-edge pending flag for line 12: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 11 | `FPIF11` | rc_w1 | Falling-edge pending flag for line 11: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 10 | `FPIF10` | rc_w1 | Falling-edge pending flag for line 10: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 9 | `FPIF9` | rc_w1 | Falling-edge pending flag for line 9: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 8 | `FPIF8` | rc_w1 | Falling-edge pending flag for line 8: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 7 | `FPIF7` | rc_w1 | Falling-edge pending flag for line 7: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 6 | `FPIF6` | rc_w1 | Falling-edge pending flag for line 6: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 5 | `FPIF5` | rc_w1 | Falling-edge pending flag for line 5: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 4 | `FPIF4` | rc_w1 | Falling-edge pending flag for line 4: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 3 | `FPIF3` | rc_w1 | Falling-edge pending flag for line 3: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 2 | `FPIF2` | rc_w1 | Falling-edge pending flag for line 2: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 1 | `FPIF1` | rc_w1 | Falling-edge pending flag for line 1: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |
| 0 | `FPIF0` | rc_w1 | Falling-edge pending flag for line 0: 1 means pending. Write 1 to acknowledge; 0 has no effect. The corresponding rising flag is independent. |

### EXTI_RTSR2

Offset: `0x020`. Reset: `0x0000 0000`. [RM0490 ch 14.5.6](../../stm32c0-ref-manual.pdf#page=271).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### EXTI_FTSR2

Offset: `0x024`. Reset: `0x0000 0000`. [RM0490 ch 14.5.7](../../stm32c0-ref-manual.pdf#page=271).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### EXTI_SWIER2

Offset: `0x028`. Reset: `0x0000 0000`. [RM0490 ch 14.5.8](../../stm32c0-ref-manual.pdf#page=272).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### EXTI_RPR2

Offset: `0x02C`. Reset: `0x0000 0000`. [RM0490 ch 14.5.9](../../stm32c0-ref-manual.pdf#page=272).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### EXTI_FPR2

Offset: `0x030`. Reset: `0x0000 0000`. [RM0490 ch 14.5.10](../../stm32c0-ref-manual.pdf#page=273).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### EXTI_EXTICR1

Offset: `0x60`. Reset: `0x00000000`. [RM0490 ch 14.5.11](../../stm32c0-ref-manual.pdf#page=275).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | `EXTI3` | rw | Port for line 3: `0x00` PA3, `0x01` PB3, `0x02` PC3, `0x05` PF3. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 23:16 | `EXTI2` | rw | Port for line 2: `0x00` PA2, `0x01` PB2, `0x02` PC2, `0x05` PF2. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 15:8 | `EXTI1` | rw | Port for line 1: `0x00` PA1, `0x01` PB1, `0x02` PC1, `0x05` PF1. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 7:0 | `EXTI0` | rw | Port for line 0: `0x00` PA0, `0x01` PB0, `0x02` PC0, `0x05` PF0. Other values (including Port D) are reserved on C011. Use only a bonded pin. |

### EXTI_EXTICR2

Offset: `0x64`. Reset: `0x00000000`. [RM0490 ch 14.5.11](../../stm32c0-ref-manual.pdf#page=275).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | `EXTI7` | rw | Port for line 7: `0x00` PA7, `0x01` PB7, `0x02` PC7, `0x05` PF7. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 23:16 | `EXTI6` | rw | Port for line 6: `0x00` PA6, `0x01` PB6, `0x02` PC6, `0x05` PF6. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 15:8 | `EXTI5` | rw | Port for line 5: `0x00` PA5, `0x01` PB5, `0x02` PC5, `0x05` PF5. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 7:0 | `EXTI4` | rw | Port for line 4: `0x00` PA4, `0x01` PB4, `0x02` PC4, `0x05` PF4. Other values (including Port D) are reserved on C011. Use only a bonded pin. |

### EXTI_EXTICR3

Offset: `0x68`. Reset: `0x00000000`. [RM0490 ch 14.5.11](../../stm32c0-ref-manual.pdf#page=275).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | `EXTI11` | rw | Port for line 11: `0x00` PA11, `0x01` PB11, `0x02` PC11, `0x05` PF11. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 23:16 | `EXTI10` | rw | Port for line 10: `0x00` PA10, `0x01` PB10, `0x02` PC10, `0x05` PF10. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 15:8 | `EXTI9` | rw | Port for line 9: `0x00` PA9, `0x01` PB9, `0x02` PC9, `0x05` PF9. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 7:0 | `EXTI8` | rw | Port for line 8: `0x00` PA8, `0x01` PB8, `0x02` PC8, `0x05` PF8. Other values (including Port D) are reserved on C011. Use only a bonded pin. |

### EXTI_EXTICR4

Offset: `0x6C`. Reset: `0x00000000`. [RM0490 ch 14.5.11](../../stm32c0-ref-manual.pdf#page=275).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | `EXTI15` | rw | Port for line 15: `0x00` PA15, `0x01` PB15, `0x02` PC15, `0x05` PF15. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 23:16 | `EXTI14` | rw | Port for line 14: `0x00` PA14, `0x01` PB14, `0x02` PC14, `0x05` PF14. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 15:8 | `EXTI13` | rw | Port for line 13: `0x00` PA13, `0x01` PB13, `0x02` PC13, `0x05` PF13. Other values (including Port D) are reserved on C011. Use only a bonded pin. |
| 7:0 | `EXTI12` | rw | Port for line 12: `0x00` PA12, `0x01` PB12, `0x02` PC12, `0x05` PF12. Other values (including Port D) are reserved on C011. Use only a bonded pin. |

### EXTI_IMR1

Offset: `0x080`. Reset: `0xFFF8 0000`. [RM0490 ch 14.5.12](../../stm32c0-ref-manual.pdf#page=275).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `IM31` | rw | CPU wake-up with interrupt mask on line 31.<br>`0`: Wake-up with interrupt masked<br>`1`: Wake-up with interrupt unmasked<br>Setting/clearing this bit unmasks/masks the CPU wake-up with interrupt, by an event on the corresponding line. |
| 30:26 | Reserved | — | Reserved; preserve the reset value. |
| 25 | `IM25` | rw | CPU wake-up with interrupt mask on line 25.<br>`0`: Wake-up with interrupt masked<br>`1`: Wake-up with interrupt unmasked<br>Setting/clearing each bit unmasks/masks the CPU wake-up with interrupt, by an event on the corresponding line. |
| 24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | `IM23` | rw | CPU wake-up with interrupt mask on line 23.<br>`0`: Wake-up with interrupt masked<br>`1`: Wake-up with interrupt unmasked<br>Setting/clearing each bit unmasks/masks the CPU wake-up with interrupt, by an event on the corresponding line. |
| 22:20 | Reserved | — | Reserved; preserve the reset value. |
| 19 | `IM19` | rw | CPU wake-up with interrupt mask on line 19.<br>`0`: Wake-up with interrupt masked<br>`1`: Wake-up with interrupt unmasked<br>Setting/clearing this bit unmasks/masks the CPU wake-up with interrupt, by an event on the corresponding line. |
| 18:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `IM15` | rw | Line 15 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 14 | `IM14` | rw | Line 14 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 13 | `IM13` | rw | Line 13 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 12 | `IM12` | rw | Line 12 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 11 | `IM11` | rw | Line 11 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 10 | `IM10` | rw | Line 10 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 9 | `IM9` | rw | Line 9 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 8 | `IM8` | rw | Line 8 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 7 | `IM7` | rw | Line 7 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 6 | `IM6` | rw | Line 6 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 5 | `IM5` | rw | Line 5 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 4 | `IM4` | rw | Line 4 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 3 | `IM3` | rw | Line 3 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 2 | `IM2` | rw | Line 2 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 1 | `IM1` | rw | Line 1 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |
| 0 | `IM0` | rw | Line 0 interrupt mask: 0 masked; 1 unmasked. NVIC enable and priority are separate. |

### EXTI_EMR1

Offset: `0x084`. Reset: `0x0000 0000`. [RM0490 ch 14.5.13](../../stm32c0-ref-manual.pdf#page=276).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `EM31` | rw | CPU wake-up with event generation mask on line 31.<br>`0`: Wake-up with event generation masked<br>`1`: Wake-up with event generation unmasked<br>Setting/clearing this bit unmasks/masks the CPU wake-up with event generation on the corresponding line. |
| 30:26 | Reserved | — | Reserved; preserve the reset value. |
| 25 | `EM25` | rw | CPU wake-up with event generation mask on line 25.<br>`0`: Wake-up with event generation masked<br>`1`: Wake-up with event generation unmasked<br>Setting/clearing this bit unmasks/masks the CPU wake-up with event generation on the corresponding line. |
| 24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | `EM23` | rw | CPU wake-up with event generation mask on line 23.<br>`0`: Wake-up with event generation masked<br>`1`: Wake-up with event generation unmasked<br>Setting/clearing this bit unmasks/masks the CPU wake-up with event generation on the corresponding line. |
| 22:20 | Reserved | — | Reserved; preserve the reset value. |
| 19 | `EM19` | rw | CPU wake-up with event generation mask on line 19.<br>`0`: Wake-up with event generation masked<br>`1`: Wake-up with event generation unmasked<br>Setting/clearing this bit unmasks/masks the CPU wake-up with event generation on the corresponding line. |
| 18:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `EM15` | rw | Line 15 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 14 | `EM14` | rw | Line 14 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 13 | `EM13` | rw | Line 13 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 12 | `EM12` | rw | Line 12 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 11 | `EM11` | rw | Line 11 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 10 | `EM10` | rw | Line 10 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 9 | `EM9` | rw | Line 9 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 8 | `EM8` | rw | Line 8 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 7 | `EM7` | rw | Line 7 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 6 | `EM6` | rw | Line 6 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 5 | `EM5` | rw | Line 5 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 4 | `EM4` | rw | Line 4 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 3 | `EM3` | rw | Line 3 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 2 | `EM2` | rw | Line 2 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 1 | `EM1` | rw | Line 1 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |
| 0 | `EM0` | rw | Line 0 event mask: 0 masked; 1 unmasked. Event delivery is distinct from interrupt delivery. |

### EXTI_IMR2

Offset: `0x090`. Reset: `0x0000 0000`. [RM0490 ch 14.5.14](../../stm32c0-ref-manual.pdf#page=276).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### EXTI_EMR2

Offset: `0x094`. Reset: `0x0000 0000`. [RM0490 ch 14.5.15](../../stm32c0-ref-manual.pdf#page=277).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

[Reference index](../README.md)
