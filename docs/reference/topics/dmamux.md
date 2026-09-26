# DMAMUX — register reference

Base: `0x40020800`. DMAMUX selects the peripheral request and optional gating;
it does not store transfer addresses or lengths. C011 uses DMAMUX channels **0–2**
for DMA channels **1–3**. Request IDs must come from the mapping table for an
implemented peripheral (ch 12.3.2); they are not IRQ numbers.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [DMAMUX_CxCR](#dmamux_cxcr) | Route a request source and configure synchronization/event gating. | ch 12.6.1 |
| [DMAMUX_CSR](#dmamux_csr) | Read synchronization-overrun flags. | ch 12.6.2 |
| [DMAMUX_CFR](#dmamux_cfr) | Clear synchronization-overrun flags. | ch 12.6.3 |
| [DMAMUX_RGxCR](#dmamux_rgxcr) | Configure a trigger-driven DMA request generator. | ch 12.6.4 |
| [DMAMUX_RGSR](#dmamux_rgsr) | Read request-generator overrun flags. | ch 12.6.5 |
| [DMAMUX_RGCFR](#dmamux_rgcfr) | Clear request-generator overrun flags. | ch 12.6.6 |

## Registers

### DMAMUX_CxCR

Offset: `0x000 + 0x04 * x (x = 0 to 2 on C011)`. Reset: `0x0000 0000`. [RM0490 ch 12.6.1](../../stm32c0-ref-manual.pdf#page=253).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:29 | Reserved | — | Reserved; preserve the reset value. |
| 28:24 | `SYNC_ID` | rw | Input ID (decimal): 0–15 = EXTI0–EXTI15; 16–18 = DMAMUX events 0–2. Input 19 corresponds to absent C011 channel 3; 20–21 and 23–31 are reserved. The family table labels 22 as TIM14_TRGO; see the source discrepancy below before using it. |
| 23:19 | `NBREQ` | rw | Number of requests to forward minus one: 0–31 encodes 1–32 requests after synchronization, and/or before emitting an output event. Change only when SE = 0 and EGE = 0. |
| 18:17 | `SPOL` | rw | Synchronization polarity.<br>`00`: No event (no synchronization, no detection).<br>`01`: Rising edge<br>`10`: Falling edge<br>`11`: Rising and falling edges<br>Defines the edge polarity of the selected synchronization input: |
| 16 | `SE` | rw | Synchronization enable.<br>`0`: Synchronization disabled<br>`1`: Synchronization enabled |
| 15:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `EGE` | rw | Event generation enable.<br>`0`: Event generation disabled<br>`1`: Event generation enabled |
| 8 | `SOIE` | rw | Synchronization overrun interrupt enable.<br>`0`: Interrupt disabled<br>`1`: Interrupt enabled |
| 7:6 | Reserved | — | Reserved; preserve the reset value. |
| 5:0 | `DMAREQ_ID` | rw | Request-source ID (decimal); use the complete C011 mapping below. ID 0 means no request input. |

### DMAMUX_CSR

Offset: `0x080`. Reset: `0x0000 0000`. [RM0490 ch 12.6.2](../../stm32c0-ref-manual.pdf#page=254).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:3 | Reserved | — | Reserved on C011; only multiplexer channels 0–2 exist. |
| 2 | `SOF2` | r | Synchronization overrun on channel 2; clear by writing CSOF2 in CFR. |
| 1 | `SOF1` | r | Synchronization overrun on channel 1; clear by writing CSOF1 in CFR. |
| 0 | `SOF0` | r | Synchronization overrun on channel 0; clear by writing CSOF0 in CFR. |

### DMAMUX_CFR

Offset: `0x084`. Reset: `0x0000 0000`. [RM0490 ch 12.6.3](../../stm32c0-ref-manual.pdf#page=254).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:3 | Reserved | — | Reserved on C011; only multiplexer channels 0–2 exist. |
| 2 | `CSOF2` | w | Write 1 to clear channel 2 synchronization overrun; 0 has no effect. |
| 1 | `CSOF1` | w | Write 1 to clear channel 1 synchronization overrun; 0 has no effect. |
| 0 | `CSOF0` | w | Write 1 to clear channel 0 synchronization overrun; 0 has no effect. |

### DMAMUX_RGxCR

Offset: `0x100 + 0x04 * x (x = 0 to 3)`. Reset: `0x0000 0000`. [RM0490 ch 12.6.4](../../stm32c0-ref-manual.pdf#page=255).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:19 | `GNBREQ` | rw | Requests per generator trigger minus one: 0–31 encodes 1–32. Change only with GE = 0. |
| 18:17 | `GPOL` | rw | DMA request generator trigger polarity.<br>`00`: No event, i.e. no trigger detection nor generation.<br>`01`: Rising edge<br>`10`: Falling edge<br>`11`: Rising and falling edges<br>Defines the edge polarity of the selected trigger input |
| 16 | `GE` | rw | DMA request generator channel x enable.<br>`0`: DMA request generator channel x disabled<br>`1`: DMA request generator channel x enabled |
| 15:9 | Reserved | — | Reserved; preserve the reset value. |
| 8 | `OIE` | rw | Trigger overrun interrupt enable.<br>`0`: Interrupt on a trigger overrun event occurrence is disabled<br>`1`: Interrupt on a trigger overrun event occurrence is enabled |
| 7:5 | Reserved | — | Reserved; preserve the reset value. |
| 4:0 | `SIG_ID` | rw | Input ID (decimal): 0–15 = EXTI0–EXTI15; 16–18 = DMAMUX events 0–2. Input 19 corresponds to absent C011 channel 3; 20–21 and 23–31 are reserved. The family table labels 22 as TIM14_TRGO; see the source discrepancy below before using it. |

### DMAMUX_RGSR

Offset: `0x140`. Reset: `0x0000 0000`. [RM0490 ch 12.6.5](../../stm32c0-ref-manual.pdf#page=256).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:4 | Reserved | — | Reserved; preserve the reset value. |
| 3 | `OF3` | r | Generator 3 received a new trigger before its previous request count finished. Clear through RGCFR.COF3. |
| 2 | `OF2` | r | Generator 2 received a new trigger before its previous request count finished. Clear through RGCFR.COF2. |
| 1 | `OF1` | r | Generator 1 received a new trigger before its previous request count finished. Clear through RGCFR.COF1. |
| 0 | `OF0` | r | Generator 0 received a new trigger before its previous request count finished. Clear through RGCFR.COF0. |

### DMAMUX_RGCFR

Offset: `0x144`. Reset: `0x0000 0000`. [RM0490 ch 12.6.6](../../stm32c0-ref-manual.pdf#page=256).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:4 | Reserved | — | Reserved; preserve the reset value. |
| 3 | `COF3` | w | Write 1 to clear generator 3 overrun; 0 has no effect. |
| 2 | `COF2` | w | Write 1 to clear generator 2 overrun; 0 has no effect. |
| 1 | `COF1` | w | Write 1 to clear generator 1 overrun; 0 has no effect. |
| 0 | `COF0` | w | Write 1 to clear generator 0 overrun; 0 has no effect. |

## Request-source encodings

`DMAREQ_ID` values below are decimal. This table applies the C011 peripheral filter
to RM0490 ch 12.3.2, Table 49.

| ID | Request source |
|---|---|
| 0 | No request |
| 1–4 | DMAMUX request generators 0–3 |
| 5 | ADC1 |
| 6–9 | Reserved |
| 10 / 11 | I2C1 RX / TX |
| 12–15 | Reserved on C011 |
| 16 / 17 | SPI1/I2S1 RX / TX |
| 18–19 | Reserved on C011 |
| 20–23 | TIM1 channels 1–4 |
| 24 / 25 | TIM1 trigger/commutation / update |
| 26–31 | Reserved on C011 |
| 32–35 | TIM3 channels 1–4 |
| 36 / 37 | TIM3 trigger / update |
| 38–43 | Reserved on C011 |
| 44 / 45 / 46 | TIM16 channel 1 / trigger+commutation / update |
| 47 / 48 / 49 | TIM17 channel 1 / trigger+commutation / update |
| 50 / 51 | USART1 RX / TX |
| 52 / 53 | USART2 RX / TX |
| 54–63 | Reserved on C011 |

**Source discrepancy:** Tables 50–51 name input 22 `tim14_trgo`, but ch 19 does
not document a TIM14 TRGO selection/control. Treat that route as unresolved;
use a documented EXTI or implemented DMAMUX event input instead.

[Reference index](../README.md)
