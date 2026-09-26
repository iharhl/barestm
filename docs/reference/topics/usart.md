# USART1 and USART2 — register reference

Bases: USART1 `0x40013800`, USART2 `0x40004400`. C011 has two USARTs;
advanced features differ by instance (DS13866 Table 9). The tables include both FIFO modes and the additional framing/control fields. Configure framing, oversampling and FIFO mode with `UE = 0`.
Use the actual USART kernel clock when calculating baud rate.

Repository console: USART1 TX on PA0 and RX on PA1, both AF4; see [package pins](pins.md).

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Instance capabilities

| Features | USART1 | USART2 |
|---|---|---|
| Asynchronous serial, flow control, DMA, synchronous SPI, half-duplex, driver enable | Yes | Yes |
| Smartcard, IrDA, LIN, Stop wakeup, receiver timeout, Modbus, auto-baud | Yes | No |

Fields for an unsupported feature are reserved on that instance. This is the C011
implementation from [DS13866 Table 9](../../stm32c011f6.pdf#page=25); the shared
register layouts retain those fields so their positions and restrictions stay visible.

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [USART_CR1 — FIFO enabled](#usart_cr1--fifo-enabled) | Enable USART paths and configure framing and primary interrupts. Uses FIFO status/interrupt conditions. | ch 26.8.1 |
| [USART_CR1 — FIFO disabled](#usart_cr1--fifo-disabled) | Enable USART paths and configure framing and primary interrupts. Uses single-data-register status/interrupt conditions. | ch 26.8.2 |
| [USART_CR2](#usart_cr2) | Configure stop bits, addressing and synchronous/LIN options. | ch 26.8.3 |
| [USART_CR3](#usart_cr3) | Configure DMA, flow control, driver enable and FIFO thresholds. | ch 26.8.4 |
| [USART_BRR](#usart_brr) | Set the baud-rate divisor. | ch 26.8.5 |
| [USART_GTPR](#usart_gtpr) | Configure smartcard/IrDA prescaling and guard time. | ch 26.8.6 |
| [USART_RTOR](#usart_rtor) | Set receiver timeout and smartcard block length. | ch 26.8.7 |
| [USART_RQR](#usart_rqr) | Request break, mute, auto-baud or data flushing actions. | ch 26.8.8 |
| [USART_ISR — FIFO enabled](#usart_isr--fifo-enabled) | Read transmit/receive readiness, errors and protocol status. Uses FIFO status/interrupt conditions. | ch 26.8.9 |
| [USART_ISR — FIFO disabled](#usart_isr--fifo-disabled) | Read transmit/receive readiness, errors and protocol status. Uses single-data-register status/interrupt conditions. | ch 26.8.10 |
| [USART_ICR](#usart_icr) | Clear USART status and error flags. | ch 26.8.11 |
| [USART_RDR](#usart_rdr) | Read received data. | ch 26.8.12 |
| [USART_TDR](#usart_tdr) | Supply transmit data. | ch 26.8.13 |
| [USART_PRESC](#usart_presc) | Divide the USART kernel clock before baud generation. | ch 26.8.14 |

## Registers

### USART_CR1 — FIFO enabled

Offset: `0x00`. Reset: `0x0000 0000`. [RM0490 ch 26.8.1](../../stm32c0-ref-manual.pdf#page=795).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `RXFFIE` | rw | RXFIFO full interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when RXFF = 1 in the USART_ISR register |
| 30 | `TXFEIE` | rw | TXFIFO empty interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when TXFE = 1 in the USART_ISR register |
| 29 | `FIFOEN` | rw | FIFO mode enable.<br>`0`: FIFO mode is disabled.<br>`1`: FIFO mode is enabled.<br>Change only with UE = 0.<br>FIFO mode can be used on standard UART communication, in SPI master/slave mode and in smartcard modes only. It must not be enabled in IrDA and LIN modes. |
| 28 | `M1` | rw | High bit of M1:M0 word length: `00` 8 bits; `01` 9 bits; `10` 7 bits; `11` reserved. Parity, when enabled, occupies the highest word bit.<br>Change only with UE = 0. |
| 27 | `EOBIE` | rw | End-of-block interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when the EOBF flag is set in the USART_ISR register<br>If the USART does not support smartcard mode, this bit is reserved; preserve the reset value. |
| 26 | `RTOIE` | rw | Receiver timeout interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when the RTOF bit is set in the USART_ISR register.<br>If the USART does not support the Receiver timeout feature, this bit is reserved; preserve the reset value. |
| 25:21 | `DEAT` | rw | Driver-enable assertion delay before the start bit, 0–31 sample periods. Each sample period is 1/8 or 1/16 bit time according to OVER8.<br>Change only with UE = 0. |
| 20:16 | `DEDT` | rw | Driver-enable deassertion delay after the final stop bit, 0–31 sample periods (1/8 or 1/16 bit time). New data during this interval waits for DEDT and the next DEAT.<br>Change only with UE = 0. |
| 15 | `OVER8` | rw | Oversampling mode.<br>`0`: Oversampling by 16<br>`1`: Oversampling by 8<br>Change only with UE = 0.<br>In LIN, IrDA and smartcard modes, this bit must be kept cleared. |
| 14 | `CMIE` | rw | Character match interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when the CMF bit is set in the USART_ISR register. |
| 13 | `MME` | rw | Mute mode enable.<br>`0`: Receiver in active mode permanently<br>`1`: Receiver can switch between mute mode and active mode.<br> |
| 12 | `M0` | rw | Low bit of M1:M0; encodings are listed at M1 in this register.<br>Change only with UE = 0. |
| 11 | `WAKE` | rw | Receiver wake-up method.<br>`0`: Idle line<br>`1`: Address mark<br>Change only with UE = 0.<br> |
| 10 | `PCE` | rw | Parity control enable.<br>`0`: Parity control disabled<br>`1`: Parity control enabled<br>Change only with UE = 0.<br>When the parity control is enabled, the computed parity is inserted at the MSB position (9th bit if M = 1; 8th bit if M = 0) and the parity is checked on the received data. |
| 9 | `PS` | rw | Parity selection.<br>`0`: Even parity<br>`1`: Odd parity<br>Change only with UE = 0.<br> |
| 8 | `PEIE` | rw | PE interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever PE = 1 in the USART_ISR register |
| 7 | `TXFNFIE` | rw | TXFIFO not-full interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever TXFNF =1 in the USART_ISR register |
| 6 | `TCIE` | rw | Transmission complete interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever TC = 1 in the USART_ISR register |
| 5 | `RXFNEIE` | rw | RXFIFO not empty interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever ORE = 1 or RXFNE = 1 in the USART_ISR register |
| 4 | `IDLEIE` | rw | IDLE interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever IDLE = 1 in the USART_ISR register |
| 3 | `TE` | rw | Transmitter enable.<br>`0`: Transmitter is disabled<br>`1`: Transmitter is enabled<br> During transmission, a low pulse on the TE bit ('0' followed by '1') sends a preamble (idle line) after the current word, except in smartcard mode. In order to generate an idle character, the TE must not be immediately written to '1'. In smartcard mode, when TE is set, there is a 1 bit-time delay before the transmission starts. |
| 2 | `RE` | rw | Receiver enable.<br>`0`: Receiver is disabled<br>`1`: Receiver is enabled and begins searching for a start bit<br> |
| 1 | `UESM` | rw | USART enable in low-power mode.<br>`0`: USART not able to wake up the MCU from low-power mode.<br>`1`: USART able to wake up the MCU from low-power mode.<br>When this bit is cleared, the USART cannot wake up the MCU from low-power mode. It is recommended to set the UESM bit just before entering low-power mode and clear it when exit from low-power mode. If the USART does not support the wake-up from Stop feature, this bit is reserved; preserve the reset value. |
| 0 | `UE` | rw | USART enable.<br>`0`: USART prescaler and outputs disabled, low-power mode<br>`1`: USART enabled<br>When this bit is cleared, the USART prescalers and outputs are stopped immediately, and all current operations are discarded. The USART configuration is kept, but all the USART_ISR status flags are reset. To enter low-power mode without generating errors on the line, the TE bit must be previously reset and the software must wait for the TC bit in the USART_ISR to be set before resetting the UE bit. The DMA requests are also reset when UE = 0 so the DMA channel must be disabled before resetting the UE bit. In smartcard mode, (SCEN = 1), the CK is always available when CLKEN = 1, regardless of the UE bit value. |

### USART_CR1 — FIFO disabled

Offset: `0x00`. Reset: `0x0000 0000`. [RM0490 ch 26.8.2](../../stm32c0-ref-manual.pdf#page=798).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | Reserved | — | Reserved; preserve the reset value. |
| 29 | `FIFOEN` | rw | FIFO mode enable.<br>`0`: FIFO mode is disabled.<br>`1`: FIFO mode is enabled.<br>Change only with UE = 0.<br>FIFO mode can be used on standard UART communication, in SPI master/slave mode and in smartcard modes only. It must not be enabled in IrDA and LIN modes. |
| 28 | `M1` | rw | High bit of M1:M0 word length: `00` 8 bits; `01` 9 bits; `10` 7 bits; `11` reserved. Parity, when enabled, occupies the highest word bit.<br>Change only with UE = 0. |
| 27 | `EOBIE` | rw | End of Bbock interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when the EOBF flag is set in the USART_ISR register<br>If the USART does not support smartcard mode, this bit is reserved; preserve the reset value. |
| 26 | `RTOIE` | rw | Receiver timeout interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when the RTOF bit is set in the USART_ISR register.<br>If the USART does not support the Receiver timeout feature, this bit is reserved; preserve the reset value. |
| 25:21 | `DEAT` | rw | Driver-enable assertion delay before the start bit, 0–31 sample periods. Each sample period is 1/8 or 1/16 bit time according to OVER8.<br>Change only with UE = 0. |
| 20:16 | `DEDT` | rw | Driver-enable deassertion delay after the final stop bit, 0–31 sample periods (1/8 or 1/16 bit time). New data during this interval waits for DEDT and the next DEAT.<br>Change only with UE = 0. |
| 15 | `OVER8` | rw | Oversampling mode.<br>`0`: Oversampling by 16<br>`1`: Oversampling by 8<br>Change only with UE = 0.<br>In LIN, IrDA and smartcard modes, this bit must be kept cleared. |
| 14 | `CMIE` | rw | Character match interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when the CMF bit is set in the USART_ISR register. |
| 13 | `MME` | rw | Mute mode enable.<br>`0`: Receiver in active mode permanently<br>`1`: Receiver can switch between mute mode and active mode.<br> |
| 12 | `M0` | rw | Low bit of M1:M0; encodings are listed at M1 in this register.<br>Change only with UE = 0. |
| 11 | `WAKE` | rw | Receiver wake-up method.<br>`0`: Idle line<br>`1`: Address mark<br>Change only with UE = 0.<br> |
| 10 | `PCE` | rw | Parity control enable.<br>`0`: Parity control disabled<br>`1`: Parity control enabled<br>Change only with UE = 0.<br>When the parity control is enabled, the computed parity is inserted at the MSB position (9th bit if M = 1; 8th bit if M = 0) and the parity is checked on the received data. |
| 9 | `PS` | rw | Parity selection.<br>`0`: Even parity<br>`1`: Odd parity<br>Change only with UE = 0.<br> |
| 8 | `PEIE` | rw | PE interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever PE = 1 in the USART_ISR register |
| 7 | `TXEIE` | rw | Transmit data register empty.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever TXE =1 in the USART_ISR register |
| 6 | `TCIE` | rw | Transmission complete interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever TC = 1 in the USART_ISR register |
| 5 | `RXNEIE` | rw | Receive data register not empty.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever ORE = 1 or RXNE = 1 in the USART_ISR register |
| 4 | `IDLEIE` | rw | IDLE interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever IDLE = 1 in the USART_ISR register |
| 3 | `TE` | rw | Transmitter enable.<br>`0`: Transmitter is disabled<br>`1`: Transmitter is enabled<br> During transmission, a low pulse on the TE bit ('0' followed by '1') sends a preamble (idle line) after the current word, except in smartcard mode. In order to generate an idle character, the TE must not be immediately written to '1'. In smartcard mode, when TE is set, there is a 1 bit-time delay before the transmission starts. |
| 2 | `RE` | rw | Receiver enable.<br>`0`: Receiver is disabled<br>`1`: Receiver is enabled and begins searching for a start bit<br> |
| 1 | `UESM` | rw | USART enable in low-power mode.<br>`0`: USART not able to wake up the MCU from low-power mode.<br>`1`: USART able to wake up the MCU from low-power mode.<br>When this bit is cleared, the USART cannot wake up the MCU from low-power mode. It is recommended to set the UESM bit just before entering low-power mode and clear it when exit from low-power mode. If the USART does not support the wake-up from Stop feature, this bit is reserved; preserve the reset value. |
| 0 | `UE` | rw | USART enable.<br>`0`: USART prescaler and outputs disabled, low-power mode<br>`1`: USART enabled<br>When this bit is cleared, the USART prescalers and outputs are stopped immediately, and all current operations are discarded. The USART configuration is kept, but all the USART_ISR status flags are reset. To enter low-power mode without generating errors on the line, the TE bit must be previously reset and the software must wait for the TC bit in the USART_ISR to be set before resetting the UE bit. The DMA requests are also reset when UE = 0 so the DMA channel must be disabled before resetting the UE bit. In smartcard mode, (SCEN = 1), the CK pin is always available when CLKEN = 1, regardless of the UE bit value. |

### USART_CR2

Offset: `0x04`. Reset: `0x0000 0000`. [RM0490 ch 26.8.3](../../stm32c0-ref-manual.pdf#page=802).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | `ADD` | rw | Address of the USART node.<br>These bits give the address of the USART node in mute mode or a character code to be recognized in low-power or Run mode: The MSB of the character sent by the transmitter should be equal to 1. In 4-bit address mark detection, only ADD[3:0] bits are used. When WUS[1:0] is programmed to 0b00 (WUF active on address match), the wake-up from low-power mode is performed when the received character corresponds to the character programmed through ADD[6:0] or ADD[3:0] bitfield (depending on ADDM7 bit), and WUF interrupt is enabled by setting WUFIE bit. The MSB of the character sent by transmitter should be equal to 1. – In Run mode with mute mode inactive (for example, end-of-block detection in ModBus protocol): the whole received character (8 bits) is compared to ADD[7:0] value and CMF flag is set on match. These bits can only be written when the reception is disabled (RE = 0) or when the USART is disabled (UE = 0). |
| 23 | `RTOEN` | rw | Receiver timeout enable.<br>`0`: Receiver timeout feature disabled.<br>`1`: Receiver timeout feature enabled. When this feature is enabled, the RTOF flag in the USART_ISR register is set if the RX line is idle (no reception) for the duration programmed in the RTOR (receiver timeout register).<br>If the USART does not support the Receiver timeout feature, this bit is reserved; preserve the reset value. |
| 22:21 | `ABRMOD` | rw | Auto baud rate mode.<br>`00`: Measurement of the start bit is used to detect the baud rate.<br>`01`: Falling edge to falling edge measurement (the received frame must start with a single bit = 1 and Frame = Start10xxxxxx)<br>`10`: 0x7F frame detection.<br>`11`: 0x55 frame detection This bitfield can only be written when ABREN = 0 or the USART is disabled (UE = 0).<br>If DATAINV = 1 and/or MSBFIRST = 1 the patterns must be the same on the line, for example 0xAA for MSBFIRST) If the USART does not support the auto baud rate feature, this bit is reserved; preserve the reset value. |
| 20 | `ABREN` | rw | Auto baud rate enable.<br>`0`: Auto baud rate detection is disabled.<br>`1`: Auto baud rate detection is enabled.<br>If the USART does not support the auto baud rate feature, this bit is reserved; preserve the reset value. |
| 19 | `MSBFIRST` | rw | Most significant bit first.<br>`0`: Data is transmitted/received with data bit 0 first, following the start bit.<br>`1`: Data is transmitted/received with the MSB (bit 7/8) first, following the start bit.<br>Change only with UE = 0. |
| 18 | `DATAINV` | rw | Binary data inversion.<br>`0`: Logical data from the data register are send/received in positive/direct logic. (1 = H, 0 = L)<br>`1`: Logical data from the data register are send/received in negative/inverse logic. (1 = L, 0 = H). The parity bit is also inverted.<br>Change only with UE = 0. |
| 17 | `TXINV` | rw | TX pin active level inversion.<br>`0`: TX pin signal works using the standard logic levels (VDD =1/idle, Gnd = 0/mark)<br>`1`: TX pin signal values are inverted (VDD =0/mark, Gnd = 1/idle). This enables the use of an external inverter on the TX line.<br>Change only with UE = 0. |
| 16 | `RXINV` | rw | RX pin active level inversion.<br>`0`: RX pin signal works using the standard logic levels (VDD =1/idle, Gnd = 0/mark)<br>`1`: RX pin signal values are inverted (VDD =0/mark, Gnd = 1/idle). This enables the use of an external inverter on the RX line.<br>Change only with UE = 0. |
| 15 | `SWAP` | rw | Swap TX/RX pins.<br>`0`: TX/RX pins are used as defined in standard pinout<br>`1`: The TX and RX pins functions are swapped. This enables to work in the case of a cross-wired connection to another UART.<br>Change only with UE = 0. |
| 14 | `LINEN` | rw | LIN mode enable.<br>`0`: LIN mode disabled<br>`1`: LIN mode enabled The LIN mode enables the capability to send LIN synchronous breaks (13 low bits) using the SBKRQ bit in the USART_CR1 register, and to detect LIN Sync breaks.<br>Change only with UE = 0.<br>If the USART does not support LIN mode, this bit is reserved; preserve the reset value. |
| 13:12 | `STOP` | rw | Stop bits.<br>`00`: 1 stop bit<br>`01`: 0.5 stop bit.<br>`10`: 2 stop bits<br>`11`: 1.5 stop bits<br>Change only with UE = 0.<br>Used for programming the stop bits. |
| 11 | `CLKEN` | rw | Clock enable.<br>`0`: CK pin disabled<br>`1`: CK pin enabled<br>Change only with UE = 0.<br>This bit enables the user to enable the CK pin. If neither synchronous mode nor smartcard mode is supported, this bit is reserved; preserve the reset value. In smartcard mode, in order to provide correctly the CK clock to the smartcard, the steps below must be respected: UE = 0 SCEN = 1 GTPR configuration CLKEN= 1 UE = 1 |
| 10 | `CPOL` | rw | Clock polarity.<br>`0`: Steady low value on CK pin outside transmission window<br>`1`: Steady high value on CK pin outside transmission window<br>Change only with UE = 0.<br>This bit enables the user to select the polarity of the clock output on the CK pin in synchronous mode. It works in conjunction with the CPHA bit to produce the desired clock/data relationship If synchronous mode is not supported, this bit is reserved; preserve the reset value. |
| 9 | `CPHA` | rw | Clock phase.<br>`0`: The first clock transition is the first data capture edge<br>`1`: The second clock transition is the first data capture edge<br>Change only with UE = 0.<br>Select the phase of the clock output on the CK pin in synchronous mode. It works in conjunction with the CPOL bit to produce the desired clock/data relationship (see Figure 258 and Figure 259) If synchronous mode is not supported, this bit is reserved; preserve the reset value. |
| 8 | `LBCL` | rw | Last bit clock pulse.<br>`0`: The clock pulse of the last data bit is not output to the CK pin<br>`1`: The clock pulse of the last data bit is output to the CK pin Caution: The last bit is the 7th or 8th or 9th data bit transmitted depending on the 7 or 8 or 9 bit format selected by the M bit in the USART_CR1 register.<br>Change only with UE = 0.<br>Select whether the clock pulse associated with the last data bit transmitted (MSB) has to be output on the CK pin in synchronous mode. If synchronous mode is not supported, this bit is reserved; preserve the reset value. |
| 7 | Reserved | — | Reserved; preserve the reset value. |
| 6 | `LBDIE` | rw | LIN break detection interrupt enable.<br>`0`: Interrupt is inhibited<br>`1`: An interrupt is generated whenever LBDF = 1 in the USART_ISR register<br>Break interrupt mask (break detection using break delimiter). If LIN mode is not supported, this bit is reserved; preserve the reset value. |
| 5 | `LBDL` | rw | LIN break detection length.<br>`0`: 10-bit break detection<br>`1`: 11-bit break detection<br>Change only with UE = 0.<br>For selection between 11 bit or 10 bit break detection. If LIN mode is not supported, this bit is reserved; preserve the reset value. |
| 4 | `ADDM7` | rw | 7-bit address detection/4-bit address detection.<br>`0`: 4-bit address detection<br>`1`: 7-bit address detection (in 8-bit data mode) This bit can only be written when the USART is disabled (UE = 0)<br>For selection between 4-bit address detection or 7-bit address detection. In 7-bit and 9-bit data modes, the address detection is done on 6-bit and 8-bit address (ADD[5:0] and ADD[7:0]) respectively. |
| 3 | `DIS_NSS` | rw | NSS pin enable.<br>`0`: SPI slave selection depends on NSS input pin.<br>`1`: SPI slave is always selected and NSS input pin is ignored.<br>When the DIS_NSS bit is set, the NSS pin input is ignored. When SPI slave mode is not supported, this bit is reserved; preserve the reset value. |
| 2:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `SLVEN` | rw | Synchronous slave mode enable.<br>`0`: Slave mode disabled.<br>`1`: Slave mode enabled.<br>When the SLVEN bit is set, the synchronous slave mode is enabled. When SPI slave mode is not supported, this bit is reserved; preserve the reset value. The CPOL, CPHA and LBCL bits should not be written while the transmitter is enabled. |

### USART_CR3

Offset: `0x08`. Reset: `0x0000 0000`. [RM0490 ch 26.8.4](../../stm32c0-ref-manual.pdf#page=806).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:29 | `TXFTCFG` | rw | TXFIFO threshold configuration.<br>`000`: TXFIFO reaches 1/8 of its depth<br>`001`: TXFIFO reaches 1/4 of its depth<br>`010`: TXFIFO reaches 1/2 of its depth<br>`011`: TXFIFO reaches 3/4 of its depth<br>`100`: TXFIFO reaches 7/8 of its depth<br>`101`: TXFIFO becomes empty Remaining combinations: Reserved |
| 28 | `RXFTIE` | rw | RXFIFO threshold interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when Receive FIFO reaches the threshold programmed in RXFTCFG. |
| 27:25 | `RXFTCFG` | rw | Receive FIFO threshold configuration.<br>`000`: Receive FIFO reaches 1/8 of its depth<br>`001`: Receive FIFO reaches 1/4 of its depth<br>`010`: Receive FIFO reaches 1/2 of its depth<br>`011`: Receive FIFO reaches 3/4 of its depth<br>`100`: Receive FIFO reaches 7/8 of its depth<br>`101`: Receive FIFO becomes full Remaining combinations: Reserved |
| 24 | `TCBGTIE` | rw | Transmission complete before guard time, interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever TCBGT=1 in the USART_ISR register<br>If the USART does not support the smartcard mode, this bit is reserved; preserve the reset value. |
| 23 | `TXFTIE` | rw | TXFIFO threshold interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated when TXFIFO reaches the threshold programmed in TXFTCFG. |
| 22 | `WUFIE` | rw | Wake-up from low-power mode interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: USART interrupt generated whenever WUF = 1 in the USART_ISR register<br>WUFIE must be set before entering in low-power mode. If the USART does not support the wake-up from Stop feature, this bit is reserved; preserve the reset value. |
| 21:20 | `WUS` | rw | Wake-up from low-power mode interrupt flag selection.<br>`00`: WUF active on address match (as defined by ADD[7:0] and ADDM7)<br>`01`: Reserved.<br>`10`: WUF active on start bit detection<br>`11`: WUF active on RXNE/RXFNE.<br>Change only with UE = 0.<br>This bitfield specifies the event which activates the WUF (wake-up from low-power mode flag). If the USART does not support the wake-up from Stop feature, this bit is reserved; preserve the reset value. |
| 19:17 | `SCARCNT` | rw | Smartcard auto-retry count.<br>`0x0`: Retransmission disabled - No automatic retransmission in transmit mode. 0x1 to 0x7: number of automatic retransmission attempts (before signaling error)<br>This bitfield specifies the number of retries for transmission and reception in smartcard mode. In transmission mode, it specifies the number of automatic retransmission retries, before generating a transmission error (FE bit set). In reception mode, it specifies the number or erroneous reception trials, before generating a reception error (RXNE/RXFNE and PE bits set). This bitfield must be programmed only when the USART is disabled (UE = 0). When the USART is enabled (UE = 1), this bitfield may only be written to 0x0, in order to stop retransmission. If smartcard mode is not supported, this bit is reserved; preserve the reset value. |
| 16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `DEP` | rw | Driver enable polarity selection.<br>`0`: DE signal is active high.<br>`1`: DE signal is active low.<br>Change only with UE = 0.<br>If the Driver Enable feature is not supported, this bit is reserved; preserve the reset value. |
| 14 | `DEM` | rw | Driver enable mode.<br>`0`: DE function is disabled.<br>`1`: DE function is enabled. The DE signal is output on the RTS pin.<br>Change only with UE = 0.<br>This bit enables the user to activate the external transceiver control, through the DE signal. If the Driver Enable feature is not supported, this bit is reserved; preserve the reset value. |
| 13 | `DDRE` | rw | DMA Disable on reception error.<br>`0`: DMA is not disabled in case of reception error. The corresponding error flag is set but RXNE is kept 0 preventing from overrun. As a consequence, the DMA request is not asserted, so the erroneous data is not transferred (no DMA request), but next correct received data is transferred (used for smartcard mode).<br>`1`: DMA is disabled following a reception error. The corresponding error flag is set, as well as RXNE. The DMA request is masked until the error flag is cleared. This means that the software must first disable the DMA request (DMAR = 0) or clear RXNE/RXFNE is case FIFO mode is enabled) before clearing the error flag. This bit can only be written when the USART is disabled (UE=0). |
| 12 | `OVRDIS` | rw | Overrun disable.<br>`0`: Overrun Error Flag, ORE, is set when received data is not read before receiving new data.<br>`1`: Overrun functionality is disabled. If new data is received while the RXNE flag is still set the ORE flag is not set and the new received data overwrites the previous content of the USART_RDR register. When FIFO mode is enabled, the RXFIFO is bypassed and data is written directly in USART_RDR register. Even when FIFO management is enabled, the RXNE flag is to be used.<br>Change only with UE = 0.<br>Disable the receive overrun detection. This control bit enables checking the communication flow w/o reading the data |
| 11 | `ONEBIT` | rw | One sample bit method enable.<br>`0`: Three sample bit method<br>`1`: One sample bit method<br>Change only with UE = 0.<br>This bit enables the user to select the sample method. |
| 10 | `CTSIE` | rw | CTS interrupt enable.<br>`0`: Interrupt is inhibited<br>`1`: An interrupt is generated whenever CTSIF = 1 in the USART_ISR register<br>If the hardware flow control feature is not supported, this bit is reserved; preserve the reset value. |
| 9 | `CTSE` | rw | CTS enable.<br>`0`: CTS hardware flow control disabled<br>`1`: CTS mode enabled, data is only transmitted when the CTS input is deasserted (tied to 0). If the CTS input is asserted while data is being transmitted, then the transmission is completed before stopping. If data is written into the data register while CTS is asserted, the transmission is postponed until CTS is deasserted. This bit can only be written when the USART is disabled (UE = 0)<br>If the hardware flow control feature is not supported, this bit is reserved; preserve the reset value. |
| 8 | `RTSE` | rw | RTS enable.<br>`0`: RTS hardware flow control disabled<br>`1`: RTS output enabled, data is only requested when there is space in the receive buffer. The transmission of data is expected to cease after the current character has been transmitted. The RTS output is deasserted (pulled to 0) when data can be received.<br>Change only with UE = 0.<br>If the hardware flow control feature is not supported, this bit is reserved; preserve the reset value. |
| 7 | `DMAT` | rw | DMA enable transmitter.<br>`1`: DMA mode is enabled for transmission<br>`0`: DMA mode is disabled for transmission<br>Set/reset by software |
| 6 | `DMAR` | rw | DMA enable receiver.<br>`1`: DMA mode is enabled for reception<br>`0`: DMA mode is disabled for reception<br>Set/reset by software |
| 5 | `SCEN` | rw | Smartcard mode enable.<br>`0`: Smartcard mode disabled<br>`1`: Smartcard mode enabled<br>Change only with UE = 0.<br>Used for enabling smartcard mode. If the USART does not support smartcard mode, this bit is reserved; preserve the reset value. |
| 4 | `NACK` | rw | Smartcard NACK enable.<br>`0`: NACK transmission in case of parity error is disabled<br>`1`: NACK transmission during parity error is enabled<br>Change only with UE = 0.<br>If the USART does not support smartcard mode, this bit is reserved; preserve the reset value. |
| 3 | `HDSEL` | rw | Half-duplex selection.<br>`0`: Half duplex mode is not selected<br>`1`: Half duplex mode is selected<br>Change only with UE = 0.<br>Selection of single-wire half-duplex mode |
| 2 | `IRLP` | rw | IrDA low-power.<br>`0`: Normal mode<br>`1`: Low-power mode<br>Change only with UE = 0.<br>Used for selecting between normal and low-power IrDA modes If IrDA mode is not supported, this bit is reserved; preserve the reset value. |
| 1 | `IREN` | rw | IrDA mode enable.<br>`0`: IrDA disabled<br>`1`: IrDA enabled<br>Change only with UE = 0.<br>If IrDA mode is not supported, this bit is reserved; preserve the reset value. |
| 0 | `EIE` | rw | Error interrupt enable.<br>`0`: Interrupt inhibited<br>`1`: Interrupt generated when FE = 1 or ORE = 1 or NE = 1 or UDR = 1 (in SPI slave mode) in the USART_ISR register.<br>Error Interrupt Enable Bit is required to enable interrupt generation in case of a framing error, overrun error noise flag or SPI slave underrun error (FE = 1 or ORE = 1 or NE = 1 or UDR = 1 in the USART_ISR register). |

### USART_BRR

Offset: `0x0C`. Reset: `0x0000 0000`. [RM0490 ch 26.8.5](../../stm32c0-ref-manual.pdf#page=810).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `BRR` | rw | USART baud rate.<br>BRR[15:4] BRR[15:4] = USARTDIV[15:4] BRR[3:0] When OVER8 = 0, BRR[3:0] = USARTDIV[3:0]. When OVER8 = 1: BRR[2:0] = USARTDIV[3:0] shifted 1 bit to the right. BRR[3] must be kept cleared. |

### USART_GTPR

Offset: `0x10`. Reset: `0x0000 0000`. [RM0490 ch 26.8.6](../../stm32c0-ref-manual.pdf#page=810).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:8 | `GT` | rw | Guard time value.<br>Program the Guard time value in terms of number of baud clock periods.<br>Change only with UE = 0. If smartcard mode is not supported, this bit is reserved; preserve the reset value. |
| 7:0 | `PSC` | rw | Prescaler value.<br>`00000`: Reserved - do not program this value<br>`00001`: Divides the source clock by 1 (IrDA mode) / by 2 (smartcard mode)<br>`00010`: Divides the source clock by 2 (IrDA mode) / by 4 (smartcard mode)<br>`00011`: Divides the source clock by 3 (IrDA mode) / by 6 (smartcard mode) ..<br>`11111`: Divides the source clock by 31 (IrDA mode) / by 62 (smartcard mode) 0010 0000: Divides the source clock by 32 (IrDA mode) .. 1111 1111: Divides the source clock by 255 (IrDA mode)<br>In IrDA low-power and normal IrDA mode: PSC[7:0] = IrDA normal and low-power baud rate PSC[7:0] is used to program the prescaler for dividing the USART source clock to achieve the low-power frequency: the source clock is divided by the value given in the register (8 significant bits): In smartcard mode: PSC[4:0] = Prescaler value PSC[4:0] is used to program the prescaler for dividing the USART source clock to provide the smartcard clock.<br>Change only with UE = 0. Bits [7:5] must be kept cleared if smartcard mode is used. This bitfield is reserved and forced by hardware to '0' when the smartcard and IrDA modes are not supported. |

### USART_RTOR

Offset: `0x14`. Reset: `0x0000 0000`. [RM0490 ch 26.8.7](../../stm32c0-ref-manual.pdf#page=811).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | `BLEN` | rw | Block length.<br>This bitfield gives the Block length in smartcard T = 1 Reception. Its value equals the number of information characters + the length of the Epilogue Field (1-LEC/2-CRC) - 1. Examples: BLEN = 0: 0 information characters + LEC BLEN = 1: 0 information characters + CRC BLEN = 255: 254 information characters + CRC (total 256 characters)) In smartcard mode, the Block length counter is reset when TXE = 0 (TXFE = 0 in case FIFO mode is enabled). In this case, the Block length counter is reset when RE = 0 (receiver disabled) and/or when the EOBCF bit is written to 1. It must be programmed only once per received block. |
| 23:0 | `RTO` | rw | Receiver timeout value.<br>This bitfield gives the Receiver timeout value in terms of number of bits during which there is no activity on the RX line. This value must only be programmed once per received character. RTOR can be written on-the-fly. If the new value is lower than or equal to the counter, the RTOF flag is set. This register is reserved and forced by hardware to "0x00000000" when the Receiver timeout feature is not supported. |

### USART_RQR

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 26.8.8](../../stm32c0-ref-manual.pdf#page=812).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `TXFRQ` | w | Transmit data flush request.<br>When FIFO mode is disabled, writing '1' to this bit sets the TXE flag. This bit must be used only in smartcard mode, when data have not been sent due to errors (NACK) and the FE flag is active in the USART_ISR register. If the USART does not support smartcard mode, this bit is reserved; preserve the reset value. In FIFO mode, the TXFNF flag is reset during the flush request until TxFIFO is empty in order to ensure that no data are written in the data register. |
| 3 | `RXFRQ` | w | Receive data flush request.<br>Writing 1 to this bit empties the entire receive FIFO i.e. clears the bit RXFNE. This enables to discard the received data without reading them, and avoid an overrun condition. |
| 2 | `MMRQ` | w | Mute mode request.<br>Writing 1 to this bit puts the USART in mute mode and resets the RWU flag. |
| 1 | `SBKRQ` | w | Send break request.<br>Writing 1 to this bit sets the SBKF flag and request to send a BREAK on the line, as soon as the transmit machine is available. |
| 0 | `ABRRQ` | w | Auto baud rate request.<br>Writing 1 to this bit resets the ABRF and ABRE flags in the USART_ISR and requests an automatic baud rate measurement on the next received data frame. If the USART does not support the auto baud rate feature, this bit is reserved; preserve the reset value. |

### USART_ISR — FIFO enabled

Offset: `0x1C`. Reset: `0x0X80 00C0`. [RM0490 ch 26.8.9](../../stm32c0-ref-manual.pdf#page=813).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | Reserved | — | Reserved; preserve the reset value. |
| 27 | `TXFT` | r | TXFIFO threshold flag.<br>`0`: TXFIFO does not reach the programmed threshold.<br>`1`: TXFIFO reached the programmed threshold.<br>Set by hardware when the TXFIFO reaches the threshold programmed in TXFTCFG of USART_CR3 register i.e. the TXFIFO contains TXFTCFG empty locations. An interrupt is generated if the TXFTIE bit = 1 (bit 31) in the USART_CR3 register. |
| 26 | `RXFT` | r | RXFIFO threshold flag.<br>`0`: Receive FIFO does not reach the programmed threshold.<br>`1`: Receive FIFO reached the programmed threshold.<br>Set by hardware when the threshold programmed in RXFTCFG in USART_CR3 register is reached. This means that there are (RXFTCFG - 1) data in the Receive FIFO and one data in the USART_RDR register. An interrupt is generated if the RXFTIE bit = 1 (bit 27) in the USART_CR3 register. When the RXFTCFG threshold is configured to '101', RXFT flag is set if 16 data are available i.e. 15 data in the RXFIFO and 1 data in the USART_RDR. |
| 25 | `TCBGT` | r | Transmission complete before guard time flag.<br>`0`: Transmission is not complete or transmission is complete unsuccessfully (i.e. a NACK is received from the card)<br>`1`: Transmission is complete successfully (before Guard time completion and there is no NACK from the smart card).<br>Set when the last data written in the USART_TDR has been transmitted correctly out of the shift register. It is set by hardware in smartcard mode, if the transmission of a frame containing data is complete and if the smartcard did not send back any NACK. An interrupt is generated if TCBGTIE = 1 in the USART_CR3 register. Cleared by software, by writing 1 to the TCBGTCF in the USART_ICR register or by a write to the USART_TDR register. If the USART does not support the smartcard mode, this bit is reserved and kept at reset value. If the USART supports the smartcard mode and the smartcard mode is enabled, the TCBGT reset value is '1'. |
| 24 | `RXFF` | r | RXFIFO full.<br>`0`: RXFIFO not full.<br>`1`: RXFIFO Full.<br>Set by hardware when the number of received data corresponds to RXFIFO size + 1 (RXFIFO full + 1 data in the USART_RDR register. An interrupt is generated if the RXFFIE bit = 1 in the USART_CR1 register. |
| 23 | `TXFE` | r | TXFIFO empty.<br>`0`: TXFIFO not empty.<br>`1`: TXFIFO empty.<br>Set by hardware when TXFIFO is empty. When the TXFIFO contains at least one data, this flag is cleared. The TXFE flag can also be set by writing 1 to the bit TXFRQ (bit 4) in the USART_RQR register. An interrupt is generated if the TXFEIE bit = 1 (bit 30) in the USART_CR1 register. |
| 22 | `REACK` | r | Receive enable acknowledge flag.<br>Set/reset by hardware, when the Receive Enable value is taken into account by the USART. It can be used to verify that the USART is ready for reception before entering low-power mode. If the USART does not support the wake-up from Stop feature, this bit is reserved and kept at reset value. |
| 21 | `TEACK` | r | Transmit enable acknowledge flag.<br>Set/reset by hardware, when the Transmit Enable value is taken into account by the USART. It can be used when an idle frame request is generated by writing TE = 0, followed by TE = 1 in the USART_CR1 register, in order to respect the TE = 0 minimum period. |
| 20 | `WUF` | r | Wake-up from low-power mode flag.<br>Set by hardware, when a wake-up event is detected. It is cleared by software, writing a 1 to the WUCF in the USART_ICR register. An interrupt is generated if WUFIE = 1 in the USART_CR3 register. When UESM is cleared, WUF flag is also cleared. If the USART does not support the wake-up from Stop feature, this bit is reserved and kept at reset value. |
| 19 | `RWU` | r | Receiver wake-up from mute mode.<br>`0`: Receiver in active mode<br>`1`: Receiver in mute mode<br>It is cleared/set by hardware when a wake- up/mute sequence is recognized. When wake-up on IDLE mode is selected, this bit can only be set by software, writing 1 to the MMRQ bit in the USART_RQR register. If the USART does not support the wake-up from Stop feature, this bit is reserved and kept at reset value. |
| 18 | `SBKF` | r | Send break flag.<br>`0`: Break character transmitted<br>`1`: Break character requested by setting SBKRQ bit in USART_RQR register<br>It is set by software, by writing 1 to the SBKRQ bit in the USART_CR3 register. It is automatically reset by hardware during the stop bit of break transmission. |
| 17 | `CMF` | r | Character match flag.<br>`0`: No Character match detected<br>`1`: Character Match detected<br>Set by hardware, when a the character defined by ADD[7:0] is received. It is cleared by software, writing 1 to the CMCF in the USART_ICR register. |
| 16 | `BUSY` | r | Busy flag.<br>`0`: USART is idle (no reception)<br>`1`: Reception on going<br>Set and reset by hardware. It is reset at the end of the reception (successful or not). |
| 15 | `ABRF` | r | Auto baud rate flag.<br>Set by hardware when the automatic baud rate has been set (RXFNE is also set, generating an interrupt if RXFNEIE = 1) or when the auto baud rate operation was completed without success (ABRE = 1) (ABRE, RXFNE and FE are also set in this case) It is cleared by software, in order to request a new auto baud rate detection, by writing 1 to the ABRRQ in the USART_RQR register. If the USART does not support the auto baud rate feature, this bit is reserved and kept at reset value. |
| 14 | `ABRE` | r | Auto baud rate error.<br>Set by hardware if the baud rate measurement failed (baud rate out of range or character comparison failed) It is cleared by software, by writing 1 to the ABRRQ bit in the USART_RQR register. If the USART does not support the auto baud rate feature, this bit is reserved and kept at reset value. |
| 13 | `UDR` | r | SPI slave underrun error flag.<br>`0`: No underrun error<br>`1`: Underrun error<br>In slave transmission mode, this flag is set when the first clock pulse for data transmission appears while the software has not yet loaded any value into USART_TDR. This flag is reset by setting UDRCF bit in the USART_ICR register. If the USART does not support the SPI slave mode, this bit is reserved and kept at reset value. |
| 12 | `EOBF` | r | End of block flag.<br>`0`: End of Block not reached<br>`1`: End of Block (number of characters) reached<br>Set by hardware when a complete block has been received (for example T = 1 smartcard mode). The detection is done when the number of received bytes (from the start of the block, including the prologue) is equal or greater than BLEN + 4. An interrupt is generated if the EOBIE = 1 in the USART_CR1 register. It is cleared by software, writing 1 to the EOBCF in the USART_ICR register. If smartcard mode is not supported, this bit is reserved and kept at reset value. |
| 11 | `RTOF` | r | Receiver timeout.<br>`0`: Timeout value not reached<br>`1`: Timeout value reached without any data reception<br>Set by hardware when the timeout value, programmed in the RTOR register has lapsed, without any communication. It is cleared by software, writing 1 to the RTOCF bit in the USART_ICR register. An interrupt is generated if RTOIE = 1 in the USART_CR2 register. The counter counts even if RE = 0 but RTOF is set only when RE = 1. If the timeout has already elapsed when RE is set, then RTOF is set. If the USART does not support the Receiver timeout feature, this bit is reserved and kept at reset value. |
| 10 | `CTS` | r | CTS flag.<br>`0`: CTS line set<br>`1`: CTS line reset<br>Set/reset by hardware. If the hardware flow control feature is not supported, this bit is reserved and kept at reset value. |
| 9 | `CTSIF` | r | CTS interrupt flag.<br>`0`: No change occurred on the CTS status line<br>`1`: A change occurred on the CTS status line<br>Set by hardware when the CTS input toggles, if the CTSE bit is set. It is cleared by software, by writing 1 to the CTSCF bit in the USART_ICR register. An interrupt is generated if CTSIE = 1 in the USART_CR3 register. If the hardware flow control feature is not supported, this bit is reserved and kept at reset value. |
| 8 | `LBDF` | r | LIN break detection flag.<br>`0`: LIN Break not detected<br>`1`: LIN break detected<br>Set by hardware when the LIN break is detected. It is cleared by software, by writing 1 to the LBDCF in the USART_ICR. An interrupt is generated if LBDIE = 1 in the USART_CR2 register. If the USART does not support LIN mode, this bit is reserved and kept at reset value. |
| 7 | `TXFNF` | r | TXFIFO not full.<br>`0`: Transmit FIFO is full<br>`1`: Transmit FIFO is not full<br>TXFNF is set by hardware when TXFIFO is not full meaning that data can be written in the USART_TDR. Every write operation to the USART_TDR places the data in the TXFIFO. When the TXFIFO is full, this flag is cleared indicating that data can not be written into the USART_TDR. An interrupt is generated if the TXFNFIE bit =1 in the USART_CR1 register. The TXFNF is kept reset during the flush request until TXFIFO is empty. After sending the flush request (by setting TXFRQ bit), the flag TXFNF should be checked prior to writing in TXFIFO (TXFNF and TXFE are set at the same time). |
| 6 | `TC` | r | Transmission complete.<br>`0`: Transmission is not complete<br>`1`: Transmission is complete<br>This bit indicates that the last data written in the USART_TDR has been transmitted out of the shift register. It is set by hardware when the transmission of a frame containing data is complete and when TXFE is set. An interrupt is generated if TCIE = 1 in the USART_CR1 register. TC bit is is cleared by software, by writing 1 to the TCCF in the USART_ICR register or by a write to the USART_TDR register. If TE bit is reset and no transmission is on going, the TC bit is immediately set. |
| 5 | `RXFNE` | r | RXFIFO not empty.<br>`0`: Data is not received<br>`1`: Received data is ready to be read.<br>RXFNE bit is set by hardware when the RXFIFO is not empty, meaning that data can be read from the USART_RDR register. Every read operation from the USART_RDR frees a location in the RXFIFO. RXFNE is cleared when the RXFIFO is empty. The RXFNE flag can also be cleared by writing 1 to the RXFRQ in the USART_RQR register. An interrupt is generated if RXFNEIE = 1 in the USART_CR1 register. |
| 4 | `IDLE` | r | Idle line detected.<br>`0`: No Idle line is detected<br>`1`: Idle line is detected<br>Set by hardware when an Idle Line is detected. An interrupt is generated if IDLEIE = 1 in the USART_CR1 register. It is cleared by software, writing 1 to the IDLECF in the USART_ICR register. If mute mode is enabled (MME = 1), IDLE is set if the USART is not mute (RWU = 0), whatever the mute mode selected by the WAKE bit. If RWU = 1, IDLE is not set. |
| 3 | `ORE` | r | Overrun error.<br>`0`: No overrun error<br>`1`: Overrun error is detected<br>Set by hardware when the data currently being received in the shift register is ready to be transferred into the USART_RDR register while RXFF = 1. It is cleared by a software, writing 1 to the ORECF, in the USART_ICR register. An interrupt is generated if RXFNEIE = 1 in the USART_CR1 register, or EIE = 1 in the USART_CR3 register. When this bit is set, the USART_RDR register content is not lost but the shift register is overwritten. Permanently forced to 0 (no overrun detection) when the bit OVRDIS is set in the USART_CR3 register. |
| 2 | `NE` | r | Noise detection flag.<br>`0`: No noise is detected<br>`1`: Noise is detected<br>Set by hardware when noise is detected on a received frame. It is cleared by software, writing 1 to the NECF bit in the USART_ICR register. When the line is noise-free, the NE flag can be disabled by programming the ONEBIT bit to 1 to increase the USART tolerance to deviations (Refer to ch 26.5.8: Tolerance of the USART receiver to clock deviation on page 763). |
| 1 | `FE` | r | Framing error.<br>`0`: No Framing error is detected<br>`1`: Framing error or break character is detected<br>Set by hardware when a de-synchronization, excessive noise or a break character is detected. It is cleared by software, writing 1 to the FECF bit in the USART_ICR register. When transmitting data in smartcard mode, this bit is set when the maximum number of transmit attempts is reached without success (the card NACKs the data frame). An interrupt is generated if EIE = 1 in the USART_CR3 register. |
| 0 | `PE` | r | Parity error.<br>`0`: No parity error<br>`1`: Parity error<br>Set by hardware when a parity error occurs in receiver mode. It is cleared by software, writing 1 to the PECF in the USART_ICR register. An interrupt is generated if PEIE = 1 in the USART_CR1 register. |

### USART_ISR — FIFO disabled

Offset: `0x1C`. Reset: `0x0000 00C0`. [RM0490 ch 26.8.10](../../stm32c0-ref-manual.pdf#page=819).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:26 | Reserved | — | Reserved; preserve the reset value. |
| 25 | `TCBGT` | r | Transmission complete before guard time flag.<br>`0`: Transmission is not complete or transmission is complete unsuccessfully (i.e. a NACK is received from the card)<br>`1`: Transmission is complete successfully (before Guard time completion and there is no NACK from the smart card).<br>Set when the last data written in the USART_TDR has been transmitted correctly out of the shift register. It is set by hardware in smartcard mode, if the transmission of a frame containing data is complete and if the smartcard did not send back any NACK. An interrupt is generated if TCBGTIE = 1 in the USART_CR3 register. Cleared by software, by writing 1 to the TCBGTCF in the USART_ICR register or by a write to the USART_TDR register. If the USART does not support the smartcard mode, this bit is reserved and kept at reset value. If the USART supports the smartcard mode and the smartcard mode is enabled, the TCBGT reset value is '1'. |
| 24:23 | Reserved | — | Reserved; preserve the reset value. |
| 22 | `REACK` | r | Receive enable acknowledge flag.<br>Set/reset by hardware, when the Receive Enable value is taken into account by the USART. It can be used to verify that the USART is ready for reception before entering low-power mode. If the USART does not support the wake-up from Stop feature, this bit is reserved and kept at reset value. |
| 21 | `TEACK` | r | Transmit enable acknowledge flag.<br>Set/reset by hardware, when the Transmit Enable value is taken into account by the USART. It can be used when an idle frame request is generated by writing TE = 0, followed by TE = 1 in the USART_CR1 register, in order to respect the TE = 0 minimum period. |
| 20 | `WUF` | r | Wake-up from low-power mode flag.<br>Set by hardware, when a wake-up event is detected. It is cleared by software, writing a 1 to the WUCF in the USART_ICR register. An interrupt is generated if WUFIE = 1 in the USART_CR3 register. When UESM is cleared, WUF flag is also cleared. If the USART does not support the wake-up from Stop feature, this bit is reserved and kept at reset value. |
| 19 | `RWU` | r | Receiver wake-up from mute mode.<br>`0`: Receiver in active mode<br>`1`: Receiver in mute mode<br>It is cleared/set by hardware when a wake- up/mute sequence is recognized. When wake-up on IDLE mode is selected, this bit can only be set by software, writing 1 to the MMRQ bit in the USART_RQR register. If the USART does not support the wake-up from Stop feature, this bit is reserved and kept at reset value. |
| 18 | `SBKF` | r | Send break flag.<br>`0`: Break character transmitted<br>`1`: Break character requested by setting SBKRQ bit in USART_RQR register<br>It is set by software, by writing 1 to the SBKRQ bit in the USART_CR3 register. It is automatically reset by hardware during the stop bit of break transmission. |
| 17 | `CMF` | r | Character match flag.<br>`0`: No Character match detected<br>`1`: Character Match detected<br>Set by hardware, when a the character defined by ADD[7:0] is received. It is cleared by software, writing 1 to the CMCF in the USART_ICR register. |
| 16 | `BUSY` | r | Busy flag.<br>`0`: USART is idle (no reception)<br>`1`: Reception on going<br>Set and reset by hardware. It is reset at the end of the reception (successful or not). |
| 15 | `ABRF` | r | Auto baud rate flag.<br>Set by hardware when the automatic baud rate has been set (RXNE is also set, generating an interrupt if RXNEIE = 1) or when the auto baud rate operation was completed without success (ABRE = 1) (ABRE, RXNE and FE are also set in this case) It is cleared by software, in order to request a new auto baud rate detection, by writing 1 to the ABRRQ in the USART_RQR register. If the USART does not support the auto baud rate feature, this bit is reserved and kept at reset value. |
| 14 | `ABRE` | r | Auto baud rate error.<br>Set by hardware if the baud rate measurement failed (baud rate out of range or character comparison failed) It is cleared by software, by writing 1 to the ABRRQ bit in the USART_RQR register. If the USART does not support the auto baud rate feature, this bit is reserved and kept at reset value. |
| 13 | `UDR` | r | SPI slave underrun error flag.<br>`0`: No underrun error<br>`1`: Underrun error<br>In slave transmission mode, this flag is set when the first clock pulse for data transmission appears while the software has not yet loaded any value into USART_TDR. This flag is reset by setting UDRCF bit in the USART_ICR register. If the USART does not support the SPI slave mode, this bit is reserved and kept at reset value. |
| 12 | `EOBF` | r | End of block flag.<br>`0`: End of Block not reached<br>`1`: End of Block (number of characters) reached<br>Set by hardware when a complete block has been received (for example T = 1 smartcard mode). The detection is done when the number of received bytes (from the start of the block, including the prologue) is equal or greater than BLEN + 4. An interrupt is generated if the EOBIE = 1 in the USART_CR1 register. It is cleared by software, writing 1 to the EOBCF in the USART_ICR register. If smartcard mode is not supported, this bit is reserved and kept at reset value. |
| 11 | `RTOF` | r | Receiver timeout.<br>`0`: Timeout value not reached<br>`1`: Timeout value reached without any data reception<br>Set by hardware when the timeout value, programmed in the RTOR register has lapsed, without any communication. It is cleared by software, writing 1 to the RTOCF bit in the USART_ICR register. An interrupt is generated if RTOIE = 1 in the USART_CR2 register. The counter counts even if RE = 0 but RTOF is set only when RE = 1. If the timeout has already elapsed when RE is set, then RTOF is set. If the USART does not support the Receiver timeout feature, this bit is reserved and kept at reset value. |
| 10 | `CTS` | r | CTS flag.<br>`0`: CTS line set<br>`1`: CTS line reset<br>Set/reset by hardware. If the hardware flow control feature is not supported, this bit is reserved and kept at reset value. |
| 9 | `CTSIF` | r | CTS interrupt flag.<br>`0`: No change occurred on the CTS status line<br>`1`: A change occurred on the CTS status line<br>Set by hardware when the CTS input toggles, if the CTSE bit is set. It is cleared by software, by writing 1 to the CTSCF bit in the USART_ICR register. An interrupt is generated if CTSIE = 1 in the USART_CR3 register. If the hardware flow control feature is not supported, this bit is reserved and kept at reset value. |
| 8 | `LBDF` | r | LIN break detection flag.<br>`0`: LIN Break not detected<br>`1`: LIN break detected<br>Set by hardware when the LIN break is detected. It is cleared by software, by writing 1 to the LBDCF in the USART_ICR. An interrupt is generated if LBDIE = 1 in the USART_CR2 register. If the USART does not support LIN mode, this bit is reserved and kept at reset value. |
| 7 | `TXE` | r | Transmit data register empty.<br>`0`: Data register full<br>`1`: Data register not full<br>TXE is set by hardware when the content of the USART_TDR register has been transferred into the shift register. It is cleared by writing to the USART_TDR register. The TXE flag can also be set by writing 1 to the TXFRQ in the USART_RQR register, in order to discard the data (only in smartcard T = 0 mode, in case of transmission failure). An interrupt is generated if the TXEIE bit = 1 in the USART_CR1 register. |
| 6 | `TC` | r | Transmission complete.<br>`0`: Transmission is not complete<br>`1`: Transmission is complete<br>This bit indicates that the last data written in the USART_TDR has been transmitted out of the shift register. It is set by hardware when the transmission of a frame containing data is complete and when TXE is set. An interrupt is generated if TCIE = 1 in the USART_CR1 register. TC bit is is cleared by software, by writing 1 to the TCCF in the USART_ICR register or by a write to the USART_TDR register. If TE bit is reset and no transmission is on going, the TC bit is set immediately. |
| 5 | `RXNE` | r | Read data register not empty.<br>`0`: Data is not received<br>`1`: Received data is ready to be read.<br>RXNE bit is set by hardware when the content of the USART_RDR shift register has been transferred to the USART_RDR register. It is cleared by reading from the USART_RDR register. The RXNE flag can also be cleared by writing 1 to the RXFRQ in the USART_RQR register. An interrupt is generated if RXNEIE = 1 in the USART_CR1 register. |
| 4 | `IDLE` | r | Idle line detected.<br>`0`: No Idle line is detected<br>`1`: Idle line is detected<br>Set by hardware when an Idle Line is detected. An interrupt is generated if IDLEIE = 1 in the USART_CR1 register. It is cleared by software, writing 1 to the IDLECF in the USART_ICR register. If mute mode is enabled (MME = 1), IDLE is set if the USART is not mute (RWU = 0), whatever the mute mode selected by the WAKE bit. If RWU = 1, IDLE is not set. |
| 3 | `ORE` | r | Overrun error.<br>`0`: No overrun error<br>`1`: Overrun error is detected<br>Set by hardware when the data currently being received in the shift register is ready to be transferred into the USART_RDR register while RXNE = 1. It is cleared by a software, writing 1 to the ORECF, in the USART_ICR register. An interrupt is generated if RXNEIE = 1 or EIE = 1 in the LPUART_CR1 register, or EIE = 1 in the USART_CR3 register. When this bit is set, the USART_RDR register content is not lost but the shift register is overwritten. Permanently forced to 0 (no overrun detection) when the bit OVRDIS is set in the USART_CR3 register. |
| 2 | `NE` | r | Noise detection flag.<br>`0`: No noise is detected<br>`1`: Noise is detected<br>Set by hardware when noise is detected on a received frame. It is cleared by software, writing 1 to the NECF bit in the USART_ICR register. When the line is noise-free, the NE flag can be disabled by programming the ONEBIT bit to 1 to increase the USART tolerance to deviations (Refer to ch 26.5.8: Tolerance of the USART receiver to clock deviation on page 763). |
| 1 | `FE` | r | Framing error.<br>`0`: No Framing error is detected<br>`1`: Framing error or break character is detected<br>Set by hardware when a de-synchronization, excessive noise or a break character is detected. It is cleared by software, writing 1 to the FECF bit in the USART_ICR register. When transmitting data in smartcard mode, this bit is set when the maximum number of transmit attempts is reached without success (the card NACKs the data frame). An interrupt is generated if EIE = 1 in the USART_CR3 register. |
| 0 | `PE` | r | Parity error.<br>`0`: No parity error<br>`1`: Parity error<br>Set by hardware when a parity error occurs in receiver mode. It is cleared by software, writing 1 to the PECF in the USART_ICR register. An interrupt is generated if PEIE = 1 in the USART_CR1 register. |

### USART_ICR

Offset: `0x20`. Reset: `0x0000 0000`. [RM0490 ch 26.8.11](../../stm32c0-ref-manual.pdf#page=824).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:21 | Reserved | — | Reserved; preserve the reset value. |
| 20 | `WUCF` | w | Wake-up from low-power mode clear flag.<br>Writing 1 to this bit clears the WUF flag in the USART_ISR register. If the USART does not support the wake-up from Stop feature, this bit is reserved; preserve the reset value. |
| 19:18 | Reserved | — | Reserved; preserve the reset value. |
| 17 | `CMCF` | w | Character match clear flag.<br>Writing 1 to this bit clears the CMF flag in the USART_ISR register. |
| 16:14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | `UDRCF` | w | SPI slave underrun clear flag.<br>Writing 1 to this bit clears the UDRF flag in the USART_ISR register. If the USART does not support SPI slave mode, this bit is reserved; preserve the reset value. |
| 12 | `EOBCF` | w | End of block clear flag.<br>Writing 1 to this bit clears the EOBF flag in the USART_ISR register. If the USART does not support smartcard mode, this bit is reserved; preserve the reset value. |
| 11 | `RTOCF` | w | Receiver timeout clear flag.<br>Writing 1 to this bit clears the RTOF flag in the USART_ISR register. If the USART does not support the Receiver timeout feature, this bit is reserved; preserve the reset value. |
| 10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `CTSCF` | w | CTS clear flag.<br>Writing 1 to this bit clears the CTSIF flag in the USART_ISR register. If the hardware flow control feature is not supported, this bit is reserved; preserve the reset value. |
| 8 | `LBDCF` | w | LIN break detection clear flag.<br>Writing 1 to this bit clears the LBDF flag in the USART_ISR register. If LIN mode is not supported, this bit is reserved; preserve the reset value. |
| 7 | `TCBGTCF` | w | Transmission complete before Guard time clear flag.<br>Writing 1 to this bit clears the TCBGT flag in the USART_ISR register. |
| 6 | `TCCF` | w | Transmission complete clear flag.<br>Writing 1 to this bit clears the TC flag in the USART_ISR register. |
| 5 | `TXFECF` | w | TXFIFO empty clear flag.<br>Writing 1 to this bit clears the TXFE flag in the USART_ISR register. |
| 4 | `IDLECF` | w | Idle line detected clear flag.<br>Writing 1 to this bit clears the IDLE flag in the USART_ISR register. |
| 3 | `ORECF` | w | Overrun error clear flag.<br>Writing 1 to this bit clears the ORE flag in the USART_ISR register. |
| 2 | `NECF` | w | Noise detected clear flag.<br>Writing 1 to this bit clears the NE flag in the USART_ISR register. |
| 1 | `FECF` | w | Framing error clear flag.<br>Writing 1 to this bit clears the FE flag in the USART_ISR register. |
| 0 | `PECF` | w | Parity error clear flag.<br>Writing 1 to this bit clears the PE flag in the USART_ISR register. |

### USART_RDR

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 26.8.12](../../stm32c0-ref-manual.pdf#page=826).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:9 | Reserved | — | Reserved; preserve the reset value. |
| 8:0 | `RDR` | r | Receive data value.<br>When receiving with the parity enabled, the value read in the MSB bit is the received parity bit. |

### USART_TDR

Offset: `0x28`. Reset: `0x0000 0000`. [RM0490 ch 26.8.13](../../stm32c0-ref-manual.pdf#page=826).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:9 | Reserved | — | Reserved; preserve the reset value. |
| 8:0 | `TDR` | rw | Transmit data value.<br>When transmitting with the parity enabled (PCE bit set to 1 in the USART_CR1 register), the value written in the MSB (bit 7 or bit 8 depending on the data length) has no effect because it is replaced by the parity. This register must be written only when TXE/TXFNF = 1. |

### USART_PRESC

Offset: `0x2C`. Reset: `0x0000 0000`. [RM0490 ch 26.8.14](../../stm32c0-ref-manual.pdf#page=827).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:4 | Reserved | — | Reserved; preserve the reset value. |
| 3:0 | `PRESCALER` | rw | Clock prescaler.<br>`0000`: Input clock not divided<br>`0001`: Input clock divided by 2<br>`0010`: Input clock divided by 4<br>`0011`: Input clock divided by 6<br>`0100`: Input clock divided by 8<br>`0101`: Input clock divided by 10<br>`0110`: Input clock divided by 12<br>`0111`: Input clock divided by 16<br>`1000`: Input clock divided by 32<br>`1001`: Input clock divided by 64<br>`1010`: Input clock divided by 128<br>`1011`: Input clock divided by 256 Remaining combinations: Reserved<br>The USART input clock can be divided by a prescaler factor: When PRESCALER is programmed with a value different of the allowed ones, programmed prescaler value is 1011 i.e. input clock divided by 256. If the prescaler is not supported, this bitfield is reserved; preserve the reset value. |

[Reference index](../README.md)
