# DMA1 — register reference

Base: `0x40020000`. C011 implements DMA channels **1–3**. Configure addresses,
count, direction and widths while the channel is disabled; most configuration
fields are read-only with EN=1. Route the request through [DMAMUX](dmamux.md), clear
pending flags and then enable the channel.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [DMA_ISR](#dma_isr) | Read transfer-complete, half-transfer and error flags. | ch 11.6.1 |
| [DMA_IFCR](#dma_ifcr) | Clear DMA channel status flags. | ch 11.6.2 |
| [DMA_CCRx](#dma_ccrx) | Configure and enable a channel, its interrupts and transfer format. | ch 11.6.3 |
| [DMA_CNDTRx](#dma_cndtrx) | Set the transfer length and read the remaining item count. | ch 11.6.4 |
| [DMA_CPARx](#dma_cparx) | Set a channel's peripheral-side transfer address. | ch 11.6.5 |
| [DMA_CMARx](#dma_cmarx) | Set a channel's memory-side transfer address. | ch 11.6.6 |

## Registers

### DMA_ISR

Offset: `0x00`. Reset: `0x0000 0000`. [RM0490 ch 11.6.1](../../stm32c0-ref-manual.pdf#page=232).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | Reserved | — | Reserved; preserve the reset value. |
| 27 | Reserved | — | Reserved on C011 (family field `TEIF7`); preserve the reset value. |
| 26 | Reserved | — | Reserved on C011 (family field `HTIF7`); preserve the reset value. |
| 25 | Reserved | — | Reserved on C011 (family field `TCIF7`); preserve the reset value. |
| 24 | Reserved | — | Reserved on C011 (family field `GIF7`); preserve the reset value. |
| 23 | Reserved | — | Reserved on C011 (family field `TEIF6`); preserve the reset value. |
| 22 | Reserved | — | Reserved on C011 (family field `HTIF6`); preserve the reset value. |
| 21 | Reserved | — | Reserved on C011 (family field `TCIF6`); preserve the reset value. |
| 20 | Reserved | — | Reserved on C011 (family field `GIF6`); preserve the reset value. |
| 19 | Reserved | — | Reserved on C011 (family field `TEIF5`); preserve the reset value. |
| 18 | Reserved | — | Reserved on C011 (family field `HTIF5`); preserve the reset value. |
| 17 | Reserved | — | Reserved on C011 (family field `TCIF5`); preserve the reset value. |
| 16 | Reserved | — | Reserved on C011 (family field `GIF5`); preserve the reset value. |
| 15 | Reserved | — | Reserved on C011 (family field `TEIF4`); preserve the reset value. |
| 14 | Reserved | — | Reserved on C011 (family field `HTIF4`); preserve the reset value. |
| 13 | Reserved | — | Reserved on C011 (family field `TCIF4`); preserve the reset value. |
| 12 | Reserved | — | Reserved on C011 (family field `GIF4`); preserve the reset value. |
| 11 | `TEIF3` | r | Transfer error (TE) flag for channel 3.<br>`0`: No TE event<br>`1`: A TE event occurred. |
| 10 | `HTIF3` | r | Half transfer (HT) flag for channel 3.<br>`0`: No HT event<br>`1`: An HT event occurred. |
| 9 | `TCIF3` | r | Transfer complete (TC) flag for channel 3.<br>`0`: No TC event<br>`1`: A TC event occurred. |
| 8 | `GIF3` | r | Global interrupt flag for channel 3.<br>`0`: No TE, HT, or TC event<br>`1`: A TE, HT, or TC event occurred. |
| 7 | `TEIF2` | r | Transfer error (TE) flag for channel 2.<br>`0`: No TE event<br>`1`: A TE event occurred. |
| 6 | `HTIF2` | r | Half transfer (HT) flag for channel 2.<br>`0`: No HT event<br>`1`: An HT event occurred. |
| 5 | `TCIF2` | r | Transfer complete (TC) flag for channel 2.<br>`0`: No TC event<br>`1`: A TC event occurred. |
| 4 | `GIF2` | r | Global interrupt flag for channel 2.<br>`0`: No TE, HT, or TC event<br>`1`: A TE, HT, or TC event occurred. |
| 3 | `TEIF1` | r | Transfer error (TE) flag for channel 1.<br>`0`: No TE event<br>`1`: A TE event occurred. |
| 2 | `HTIF1` | r | Half transfer (HT) flag for channel 1.<br>`0`: No HT event<br>`1`: An HT event occurred. |
| 1 | `TCIF1` | r | Transfer complete (TC) flag for channel 1.<br>`0`: No TC event<br>`1`: A TC event occurred. |
| 0 | `GIF1` | r | Global interrupt flag for channel 1.<br>`0`: No TE, HT, or TC event<br>`1`: A TE, HT, or TC event occurred. |

### DMA_IFCR

Offset: `0x04`. Reset: `0x0000 0000`. [RM0490 ch 11.6.2](../../stm32c0-ref-manual.pdf#page=234).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | Reserved | — | Reserved; preserve the reset value. |
| 27 | Reserved | — | Reserved on C011 (family field `CTEIF7`); preserve the reset value. |
| 26 | Reserved | — | Reserved on C011 (family field `CHTIF7`); preserve the reset value. |
| 25 | Reserved | — | Reserved on C011 (family field `CTCIF7`); preserve the reset value. |
| 24 | Reserved | — | Reserved on C011 (family field `CGIF7`); preserve the reset value. |
| 23 | Reserved | — | Reserved on C011 (family field `CTEIF6`); preserve the reset value. |
| 22 | Reserved | — | Reserved on C011 (family field `CHTIF6`); preserve the reset value. |
| 21 | Reserved | — | Reserved on C011 (family field `CTCIF6`); preserve the reset value. |
| 20 | Reserved | — | Reserved on C011 (family field `CGIF6`); preserve the reset value. |
| 19 | Reserved | — | Reserved on C011 (family field `CTEIF5`); preserve the reset value. |
| 18 | Reserved | — | Reserved on C011 (family field `CHTIF5`); preserve the reset value. |
| 17 | Reserved | — | Reserved on C011 (family field `CTCIF5`); preserve the reset value. |
| 16 | Reserved | — | Reserved on C011 (family field `CGIF5`); preserve the reset value. |
| 15 | Reserved | — | Reserved on C011 (family field `CTEIF4`); preserve the reset value. |
| 14 | Reserved | — | Reserved on C011 (family field `CHTIF4`); preserve the reset value. |
| 13 | Reserved | — | Reserved on C011 (family field `CTCIF4`); preserve the reset value. |
| 12 | Reserved | — | Reserved on C011 (family field `CGIF4`); preserve the reset value. |
| 11 | `CTEIF3` | w | Transfer error flag clear for channel 3. |
| 10 | `CHTIF3` | w | Half transfer flag clear for channel 3. |
| 9 | `CTCIF3` | w | Transfer complete flag clear for channel 3. |
| 8 | `CGIF3` | w | Global interrupt flag clear for channel 3. |
| 7 | `CTEIF2` | w | Transfer error flag clear for channel 2. |
| 6 | `CHTIF2` | w | Half transfer flag clear for channel 2. |
| 5 | `CTCIF2` | w | Transfer complete flag clear for channel 2. |
| 4 | `CGIF2` | w | Global interrupt flag clear for channel 2. |
| 3 | `CTEIF1` | w | Transfer error flag clear for channel 1. |
| 2 | `CHTIF1` | w | Half transfer flag clear for channel 1. |
| 1 | `CTCIF1` | w | Transfer complete flag clear for channel 1. |
| 0 | `CGIF1` | w | Global interrupt flag clear for channel 1. |

### DMA_CCRx

Offset: `0x08 + 0x14 * (x - 1), (x = 1 to 3 on C011)`. Reset: `0x0000 0000`. [RM0490 ch 11.6.3](../../stm32c0-ref-manual.pdf#page=236).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:15 | Reserved | — | Reserved; preserve the reset value. |
| 14 | `MEM2MEM` | rw | Memory-to-memory mode.<br>`0`: Disabled<br>`1`: Enabled<br>It must not be written when the channel is enabled (EN = 1). It is read-only when the channel is enabled (EN = 1). |
| 13:12 | `PL` | rw | Priority level.<br>`00`: Low<br>`01`: Medium<br>`10`: High<br>`11`: Very high<br> It must not be written when the channel is enabled (EN = 1). It is read-only when the channel is enabled (EN = 1). |
| 11:10 | `MSIZE` | rw | Memory size.<br>`00`: 8 bits<br>`01`: 16 bits<br>`10`: 32 bits<br>`11`: Reserved<br>In memory-to-memory mode, this bitfield identifies the memory source if DIR = 1 and the memory destination if DIR = 0. In peripheral-to-peripheral mode, this bitfield identifies the peripheral source if DIR = 1 and the peripheral destination if DIR = 0.  It must not be written when the channel is enabled (EN = 1). It is read-only when the channel is enabled (EN = 1). |
| 9:8 | `PSIZE` | rw | Peripheral size.<br>`00`: 8 bits<br>`01`: 16 bits<br>`10`: 32 bits<br>`11`: Reserved<br>In memory-to-memory mode, this bitfield identifies the memory destination if DIR = 1 and the memory source if DIR = 0. In peripheral-to-peripheral mode, this bitfield identifies the peripheral destination if DIR = 1 and the peripheral source if DIR = 0.  It must not be written when the channel is enabled (EN = 1). It is read-only when the channel is enabled (EN = 1). |
| 7 | `MINC` | rw | Memory increment mode.<br>`0`: Disabled<br>`1`: Enabled<br>In memory-to-memory mode, this bit identifies the memory source if DIR = 1 and the memory destination if DIR = 0. In peripheral-to-peripheral mode, this bit identifies the peripheral source if DIR = 1 and the peripheral destination if DIR = 0. It must not be written when the channel is enabled (EN = 1). It is read-only when the channel is enabled (EN = 1). |
| 6 | `PINC` | rw | Peripheral increment mode.<br>`0`: Disabled<br>`1`: Enabled<br>Defines the increment mode for each DMA transfer to the identified peripheral. n memory-to-memory mode, this bit identifies the memory destination if DIR = 1 and the memory source if DIR = 0. In peripheral-to-peripheral mode, this bit identifies the peripheral destination if DIR = 1 and the peripheral source if DIR = 0. It must not be written when the channel is enabled (EN = 1). It is read-only when the channel is enabled (EN = 1). |
| 5 | `CIRC` | rw | Circular mode.<br>`0`: Disabled<br>`1`: Enabled<br>It must not be written when the channel is enabled (EN = 1). It is not read-only when the channel is enabled (EN = 1). |
| 4 | `DIR` | rw | Data transfer direction.<br>`0`: Read from peripheral<br>`1`: Read from memory<br>This bit must be set only in memory-to-peripheral and peripheral-to-memory modes. It must not be written when the channel is enabled (EN = 1). It is read-only when the channel is enabled (EN = 1). |
| 3 | `TEIE` | rw | Transfer error interrupt enable.<br>`0`: Disabled<br>`1`: Enabled<br>It must not be written when the channel is enabled (EN = 1). It is not read-only when the channel is enabled (EN = 1). |
| 2 | `HTIE` | rw | Half transfer interrupt enable.<br>`0`: Disabled<br>`1`: Enabled<br>It must not be written when the channel is enabled (EN = 1). It is not read-only when the channel is enabled (EN = 1). |
| 1 | `TCIE` | rw | Transfer complete interrupt enable.<br>`0`: Disabled<br>`1`: Enabled<br>It must not be written when the channel is enabled (EN = 1). It is not read-only when the channel is enabled (EN = 1). |
| 0 | `EN` | rw | Channel enable.<br>`0`: Disabled<br>`1`: Enabled<br>When a channel transfer error occurs, this bit is cleared by hardware. It can not be set again by software (channel x re-activated) until the TEIFx bit of the DMA_ISR register is cleared (by setting the CTEIFx bit of the DMA_IFCR register). |

### DMA_CNDTRx

Offset: `0x0C + 0x14 * (x - 1), (x = 1 to 3 on C011)`. Reset: `0x0000 0000`. [RM0490 ch 11.6.4](../../stm32c0-ref-manual.pdf#page=238).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `NDT` | rw | Number of data to transfer (0 to 216 - 1).<br>This bitfield is updated by hardware when the channel is enabled: – It is decremented after each single DMA 'read followed by write' transfer, indicating the remaining amount of data items to transfer. – It is kept at zero when the programmed amount of data to transfer is reached, if the channel is not in circular mode (CIRC = 0 in the DMA_CCRx register). – It is reloaded automatically by the previously programmed value, when the transfer is complete, if the channel is in circular mode (CIRC = 1).  It must not be written when the channel is enabled (EN = 1). It is read-only when the channel is enabled (EN = 1). |

### DMA_CPARx

Offset: `0x10 + 0x14 * (x - 1), (x = 1 to 3 on C011)`. Reset: `0x0000 0000`. [RM0490 ch 11.6.5](../../stm32c0-ref-manual.pdf#page=239).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `PA` | rw | Peripheral address.<br>It contains the base address of the peripheral data register from/to which the data is read/written. When PSIZE[1:0] = 01 (16 bits), bit 0 of PA[31:0] is ignored. When PSIZE[1:0] = 10 (32 bits), bits 1 and 0 of PA[31:0] are ignored. In memory-to-memory mode, this bitfield identifies the memory destination address if DIR = 1 and the memory source address if DIR = 0. In peripheral-to-peripheral mode, this bitfield identifies the peripheral destination address if DIR = 1 and the peripheral source address if DIR = 0.  It must not be written when the channel is enabled (EN = 1). It is not read-only when the channel is enabled (EN = 1). |

### DMA_CMARx

Offset: `0x14 + 0x14 * (x - 1), (x = 1 to 3 on C011)`. Reset: `0x0000 0000`. [RM0490 ch 11.6.6](../../stm32c0-ref-manual.pdf#page=240).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `MA` | rw | Peripheral address.<br>It contains the base address of the memory from/to which the data is read/written. When MSIZE[1:0] = 01 (16 bits), bit 0 of MA[31:0] is ignored. When MSIZE[1:0] = 10 (32 bits), bits 1 and 0 of MA[31:0] are ignored. In memory-to-memory mode, this bitfield identifies the memory source address if DIR = 1 and the memory destination address if DIR = 0. In peripheral-to-peripheral mode, this bitfield identifies the peripheral source address if DIR = 1 and the peripheral destination address if DIR = 0.  It must not be written when the channel is enabled (EN = 1). It is not read-only when the channel is enabled (EN = 1). |

[Reference index](../README.md)
