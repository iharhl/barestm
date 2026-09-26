# I2C1 — register reference

Base: I2C1 `0x40005400`; I2C2 is absent. Configure GPIO alternate functions
and open-drain outputs first. Bus pull-ups, rise/fall times and filters affect timing.
Controller, target and SMBus fields are included below.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [I2C_CR1](#i2c_cr1) | Enable I2C and configure filters, interrupts, DMA and protocol options. | ch 25.9.1 |
| [I2C_CR2](#i2c_cr2) | Set the transfer address/count and request START or STOP. | ch 25.9.2 |
| [I2C_OAR1](#i2c_oar1) | Configure the primary target address. | ch 25.9.3 |
| [I2C_OAR2](#i2c_oar2) | Configure the secondary target address and address mask. | ch 25.9.4 |
| [I2C_TIMINGR](#i2c_timingr) | Set clock periods and data setup/hold timing. | ch 25.9.5 |
| [I2C_TIMEOUTR](#i2c_timeoutr) | Configure bus timeout detection. | ch 25.9.6 |
| [I2C_ISR](#i2c_isr) | Read transfer progress, bus state and error flags. | ch 25.9.7 |
| [I2C_ICR](#i2c_icr) | Clear acknowledged I2C status and error flags. | ch 25.9.8 |
| [I2C_PECR](#i2c_pecr) | Read the packet-error-checking result. | ch 25.9.9 |
| [I2C_RXDR](#i2c_rxdr) | Read the received byte. | ch 25.9.10 |
| [I2C_TXDR](#i2c_txdr) | Supply the next transmit byte. | ch 25.9.11 |

## Registers

### I2C_CR1

Offset: `0x00`. Reset: `0x0000 0000`. [RM0490 ch 25.9.1](../../stm32c0-ref-manual.pdf#page=728).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | `PECEN` | rw | PEC enable.<br>`0`: PEC calculation disabled<br>`1`: PEC calculation enabled On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. Refer to ch 25.3. |
| 22 | `ALERTEN` | rw | SMBus alert enable.<br>`0`: The SMBALERT# signal on SMBA pin is not supported in host mode (SMBHEN = 1). In device mode (SMBHEN = 0), the SMBA pin is released and the alert response address header is disabled (0001100x followed by NACK).<br>`1`: The SMBALERT# signal on SMBA pin is supported in host mode (SMBHEN = 1). In device mode (SMBHEN = 0), the SMBA pin is driven low and the alert response address header is enabled (0001100x followed by ACK). On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. Refer to ch 25.3.<br>When ALERTEN = 0, the SMBA pin can be used as a standard GPIO. |
| 21 | `SMBDEN` | rw | SMBus device default address enable.<br>`0`: Device default address disabled. Address 0b1100001x is NACKed.<br>`1`: Device default address enabled. Address 0b1100001x is ACKed. On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. Refer to ch 25.3. |
| 20 | `SMBHEN` | rw | SMBus host address enable.<br>`0`: Host address disabled. Address 0b0001000x is NACKed.<br>`1`: Host address enabled. Address 0b0001000x is ACKed. On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. Refer to ch 25.3. |
| 19 | `GCEN` | rw | General call enable.<br>`0`: General call disabled. Address 0b00000000 is NACKed.<br>`1`: General call enabled. Address 0b00000000 is ACKed. |
| 18 | `WUPEN` | rw | Wake-up from Stop mode enable.<br>`0`: Wake-up from Stop mode disabled.<br>`1`: Wake-up from Stop mode enabled. On the instances of the I2C peripheral that do not support the wake-up from Stop mode feature, this bit is reserved and forced by hardware to 0. Refer to ch 25.3.<br>WUPEN can be set only when DNF[3:0] = 0000. |
| 17 | `NOSTRETCH` | rw | Clock stretching disable.<br>`0`: Clock stretching enabled<br>`1`: Clock stretching disabled<br>Disable clock stretching in target mode. It must be kept cleared in controller mode. This bit can be programmed only when the I2C peripheral is disabled (PE = 0). |
| 16 | `SBC` | rw | Target byte control.<br>`0`: Target byte control disabled<br>`1`: Target byte control enabled<br>Enable hardware byte control in target mode. |
| 15 | `RXDMAEN` | rw | DMA reception requests enable.<br>`0`: DMA mode disabled for reception<br>`1`: DMA mode enabled for reception |
| 14 | `TXDMAEN` | rw | DMA transmission requests enable.<br>`0`: DMA mode disabled for transmission<br>`1`: DMA mode enabled for transmission |
| 13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `ANFOFF` | rw | Analog noise filter OFF.<br>`0`: Analog noise filter enabled<br>`1`: Analog noise filter disabled<br>This bit can be programmed only when the I2C peripheral is disabled (PE = 0). |
| 11:8 | `DNF` | rw | Digital noise filter.<br>`0000`: Digital filter disabled<br>`0001`: Digital filter enabled and filtering capability up to one tI2CCLK ..<br>`1111`: Digital filter enabled and filtering capability up to fifteen tI2CCLK<br>The digital filter, filters spikes with a length of up to DNF[3:0] * tI2CCLK This filter can be programmed only when the I2C peripheral is disabled (PE = 0). |
| 7 | `ERRIE` | rw | Error interrupts enable.<br>`0`: Error detection interrupts disabled<br>`1`: Error detection interrupts enabled |
| 6 | `TCIE` | rw | Transfer complete interrupt enable.<br>`0`: Transfer complete interrupt disabled<br>`1`: Transfer complete interrupt enabled |
| 5 | `STOPIE` | rw | STOP detection interrupt enable.<br>`0`: STOP detection (STOPF) interrupt disabled<br>`1`: STOP detection (STOPF) interrupt enabled |
| 4 | `NACKIE` | rw | Not acknowledge received interrupt enable.<br>`0`: Not acknowledge (NACKF) received interrupts disabled<br>`1`: Not acknowledge (NACKF) received interrupts enabled |
| 3 | `ADDRIE` | rw | Address match interrupt enable (target only).<br>`0`: Address match (ADDR) interrupts disabled<br>`1`: Address match (ADDR) interrupts enabled |
| 2 | `RXIE` | rw | RX interrupt enable.<br>`0`: Receive (RXNE) interrupt disabled<br>`1`: Receive (RXNE) interrupt enabled |
| 1 | `TXIE` | rw | TX interrupt enable.<br>`0`: Transmit (TXIS) interrupt disabled<br>`1`: Transmit (TXIS) interrupt enabled |
| 0 | `PE` | rw | Peripheral enable.<br>`0`: Peripheral disabled<br>`1`: Peripheral enabled<br>When PE = 0, the I2C SCL and SDA lines are released. Internal state machines and status bits are put back to their reset value. When cleared, PE must be kept low for at least three APB clock cycles. |

### I2C_CR2

Offset: `0x04`. Reset: `0x0000 0000`. [RM0490 ch 25.9.2](../../stm32c0-ref-manual.pdf#page=731).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:27 | Reserved | — | Reserved; preserve the reset value. |
| 26 | `PECBYTE` | rs | Packet error checking byte.<br>`0`: No PEC transfer<br>`1`: PEC transmission/reception is requested On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. Refer to ch 25.3.<br>Set by software, and cleared by hardware when the PEC is transferred, or when a STOP condition or an Address matched is received, also when PE = 0. Writing 0 to this bit has no effect. This bit has no effect when RELOAD is set, and in target mode when SBC = 0. |
| 25 | `AUTOEND` | rw | Automatic end mode (controller mode).<br>`0`: Software end mode: TC flag is set when NBYTES data are transferred, stretching SCL low.<br>`1`: Automatic end mode: a STOP condition is automatically sent when NBYTES data are transferred. |
| 24 | `RELOAD` | rw | NBYTES reload mode.<br>`0`: The transfer is completed after the NBYTES data transfer (STOP or RESTART follows).<br>`1`: The transfer is not completed after the NBYTES data transfer (NBYTES is reloaded). TCR flag is set when NBYTES data are transferred, stretching SCL low. |
| 23:16 | `NBYTES` | rw | Number of bytes.<br>The number of bytes to be transmitted/received is programmed there. Don't care in target mode with SBC = 0. |
| 15 | `NACK` | rs | NACK generation (target mode).<br>`0`: An ACK is sent after current received byte.<br>`1`: A NACK is sent after current received byte.<br>The bit is set by software, cleared by hardware when the NACK is sent, or when a STOP condition or an Address matched is received, or when PE = 0. Writing 0 to this bit has no effect. Used only in target mode: in controller receiver mode, NACK is automatically generated after last byte preceding STOP or RESTART condition, whatever the NACK bit value. When hardware PEC checking is enabled (PECBYTE = 1), the PEC acknowledge value does not depend on the NACK value. |
| 14 | `STOP` | rs | STOP condition generation.<br>`0`: No STOP generation<br>`1`: STOP generation after current byte transfer<br>This bit only pertains to controller mode. It is set by software and cleared by hardware when a STOP condition is detected or when PE = 0. Writing 0 to this bit has no effect. |
| 13 | `START` | rs | START condition generation.<br>`0`: No START generation<br>`1`: RESTART/START generation: If the I2C is already in controller mode with AUTOEND = 0, setting this bit generates a repeated START condition when RELOAD = 0, after the end of the NBYTES transfer. Otherwise, setting this bit generates a START condition once the bus is free.<br>It is cleared by hardware after the START condition followed by the address sequence is sent, by an arbitration loss, by an address matched in target mode, by a timeout error detection, or when PE = 0. Writing 0 to this bit has no effect. |
| 12 | `HEAD10R` | rw | 10-bit address header only read direction (controller receiver mode).<br>`0`: The controller sends the complete 10-bit target address read sequence: START + 2 bytes 10-bit address in write direction + RESTART + first seven bits of the 10-bit address in read direction.<br>`1`: The controller sends only the first seven bits of the 10-bit address, followed by read direction. |
| 11 | `ADD10` | rw | 10-bit addressing mode (controller mode).<br>`0`: The controller operates in 7-bit addressing mode<br>`1`: The controller operates in 10-bit addressing mode |
| 10 | `RD_WRN` | rw | Transfer direction (controller mode).<br>`0`: Controller requests a write transfer<br>`1`: Controller requests a read transfer |
| 9:0 | `SADD` | rw | Target address (controller mode).<br>**Condition: In 7-bit addressing mode (ADD10 = 0): SADD[7:1] must be written with the 7-bit target address to be sent. Bits SADD[9], SADD[8] and SADD[0] are don't care.**<br>**Condition: In 10-bit addressing mode (ADD10 = 1): SADD[9:0] must be written with the 10-bit target address to be sent.** |

### I2C_OAR1

Offset: `0x08`. Reset: `0x0000 0000`. [RM0490 ch 25.9.3](../../stm32c0-ref-manual.pdf#page=733).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `OA1EN` | rw | Own address 1 enable.<br>`0`: Own address 1 disabled. The received target address OA1 is NACKed.<br>`1`: Own address 1 enabled. The received target address OA1 is ACKed. |
| 14:11 | Reserved | — | Reserved; preserve the reset value. |
| 10 | `OA1MODE` | rw | Own address 1 10-bit mode.<br>`0`: Own address 1 is a 7-bit address.<br>`1`: Own address 1 is a 10-bit address.<br>This bit can be written only when OA1EN = 0. |
| 9:0 | `OA1` | rw | Interface own target address.<br>7-bit addressing mode: OA1[7:1] contains the 7-bit own target address. Bits OA1[9], OA1[8] and OA1[0] are don't care. 10-bit addressing mode: OA1[9:0] contains the 10-bit own target address. These bits can be written only when OA1EN = 0. |

### I2C_OAR2

Offset: `0x0C`. Reset: `0x0000 0000`. [RM0490 ch 25.9.4](../../stm32c0-ref-manual.pdf#page=733).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `OA2EN` | rw | Own address 2 enable.<br>`0`: Own address 2 disabled. The received target address OA2 is NACKed.<br>`1`: Own address 2 enabled. The received target address OA2 is ACKed. |
| 14:11 | Reserved | — | Reserved; preserve the reset value. |
| 10:8 | `OA2MSK` | rw | Own address 2 masks.<br>`000`: No mask<br>`001`: OA2[1] is masked and don't care. Only OA2[7:2] are compared.<br>`010`: OA2[2:1] are masked and don't care. Only OA2[7:3] are compared.<br>`011`: OA2[3:1] are masked and don't care. Only OA2[7:4] are compared.<br>`100`: OA2[4:1] are masked and don't care. Only OA2[7:5] are compared.<br>`101`: OA2[5:1] are masked and don't care. Only OA2[7:6] are compared.<br>`110`: OA2[6:1] are masked and don't care. Only OA2[7] is compared.<br>`111`: OA2[7:1] are masked and don't care. No comparison is done, and all (except reserved) 7-bit received addresses are acknowledged.<br>These bits can be written only when OA2EN = 0. As soon as OA2MSK ≠ 0, the reserved I2C addresses (0b0000xxx and 0b1111xxx) are not acknowledged, even if the comparison matches. |
| 7:1 | `OA2` | rw | Interface address.<br>7-bit addressing mode: 7-bit address These bits can be written only when OA2EN = 0. |
| 0 | Reserved | — | Reserved; preserve the reset value. |

### I2C_TIMINGR

Offset: `0x10`. Reset: `0x0000 0000`. [RM0490 ch 25.9.5](../../stm32c0-ref-manual.pdf#page=734).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | `PRESC` | rw | Timing prescaler.<br>Prescale I2CCLK to generate the clock period tPRESC used for data setup and hold counters (refer to ch I2C timings), and for SCL high and low level counters (refer to ch I2C controller initialization). tPRESC = (PRESC + 1) x tI2CCLK |
| 27:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:20 | `SCLDEL` | rw | Data setup time.<br>Generate a delay tSCLDEL = (SCLDEL + 1) x tPRESC between SDA edge and SCL rising edge. In controller and in target modes with NOSTRETCH = 0, the SCL line is stretched low during tSCLDEL. |
| 19:16 | `SDADEL` | rw | Data hold time.<br>In controller and in target modes with NOSTRETCH = 0, the SCL line is stretched low during tSDADEL. tSDADEL= SDADEL x tPRESC |
| 15:8 | `SCLH` | rw | SCL high period (controller mode).<br>Generate the SCL high period in controller mode. tSCLH = (SCLH + 1) x tPRESC |
| 7:0 | `SCLL` | rw | SCL low period (controller mode).<br>Generate the SCL low period in controller mode. tSCLL = (SCLL + 1) x tPRESC This register must be configured when the I2C peripheral is disabled (PE = 0). |

### I2C_TIMEOUTR

Offset: `0x14`. Reset: `0x0000 0000`. [RM0490 ch 25.9.6](../../stm32c0-ref-manual.pdf#page=735).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `TEXTEN` | rw | Extended clock timeout enable.<br>`0`: Extended clock timeout detection is disabled<br>`1`: Extended clock timeout detection is enabled. When a cumulative SCL stretch for more than tLOW:EXT is done by the I2C interface, a timeout error is detected (TIMEOUT = 1). |
| 30:28 | Reserved | — | Reserved; preserve the reset value. |
| 27:16 | `TIMEOUTB` | rw | Bus timeout B.<br>Configure the cumulative clock extension timeout: – Controller mode: the controller cumulative clock low extend time (tLOW:MEXT) is detected – Target mode: the target cumulative clock low extend time (tLOW:SEXT) is detected tLOW:EXT = (TIMEOUTB + TIDLE = 01) x 2048 x tI2CCLK These bits can be written only when TEXTEN = 0. |
| 15 | `TIMOUTEN` | rw | Clock timeout enable.<br>`0`: SCL timeout detection is disabled<br>`1`: SCL timeout detection is enabled. When SCL is low for more than tTIMEOUT (TIDLE = 0) or high for more than tIDLE (TIDLE = 1), a timeout error is detected (TIMEOUT = 1). |
| 14:13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `TIDLE` | rw | Idle clock timeout detection.<br>`0`: TIMEOUTA is used to detect SCL low timeout<br>`1`: TIMEOUTA is used to detect both SCL and SDA high timeout (bus idle condition)<br>This bit can be written only when TIMOUTEN = 0. |
| 11:0 | `TIMEOUTA` | rw | Bus timeout A.<br>Configure: The SCL low timeout condition tTIMEOUT when TIDLE = 0 tTIMEOUT= (TIMEOUTA + 1) x 2048 x tI2CCLK The bus idle condition (both SCL and SDA high) when TIDLE = 1 tIDLE= (TIMEOUTA + 1) x 4 x tI2CCLK These bits can be written only when TIMOUTEN = 0. |

### I2C_ISR

Offset: `0x18`. Reset: `0x0000 0001`. [RM0490 ch 25.9.7](../../stm32c0-ref-manual.pdf#page=736).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:17 | `ADDCODE` | r | Address match code (target mode).<br>Updated with the received address when an address match event occurs (ADDR = 1). |
| 16 | `DIR` | r | Transfer direction (target mode).<br>`0`: Write transfer, target enters receiver mode.<br>`1`: Read transfer, target enters transmitter mode.<br>This flag is updated when an address match event occurs (ADDR = 1). |
| 15 | `BUSY` | r | Bus busy.<br>It is set by hardware when a START condition is detected, and cleared by hardware when a STOP condition is detected, or when PE = 0. |
| 14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | `ALERT` | r | SMBus alert.<br>This flag is set by hardware when SMBHEN = 1 (SMBus host configuration), ALERTEN = 1 and an SMBALERT# event (falling edge) is detected on SMBA pin. It is cleared by software by setting the ALERTCF bit. On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. Cleared by hardware when PE = 0. |
| 12 | `TIMEOUT` | r | Timeout or tLOW detection flag.<br>This flag is set by hardware when a timeout or extended clock timeout occurred. It is cleared by software by setting the TIMEOUTCF bit. On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. Cleared by hardware when PE = 0. |
| 11 | `PECERR` | r | PEC error in reception.<br>This flag is set by hardware when the received PEC does not match with the PEC register content. It is cleared by software by setting the PECCF bit. On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. Cleared by hardware when PE = 0. |
| 10 | `OVR` | r | Overrun/underrun (target mode).<br>This flag is set by hardware in target mode with NOSTRETCH = 1, when an overrun/underrun error occurs. It is cleared by software by setting the OVRCF bit. Cleared by hardware when PE = 0. |
| 9 | `ARLO` | r | Arbitration lost.<br>This flag is set by hardware in case of arbitration loss. It is cleared by software by setting the ARLOCF bit. Cleared by hardware when PE = 0. |
| 8 | `BERR` | r | Bus error.<br>This flag is set by hardware when a misplaced START or STOP condition is detected whereas the peripheral is involved in the transfer. It is cleared by software by setting the BERRCF bit. Cleared by hardware when PE = 0. |
| 7 | `TCR` | r | Transfer complete reload.<br>This flag is set by hardware when RELOAD = 1 and NBYTES data have been transferred. It is cleared by software when NBYTES is written to a non-zero value. Cleared by hardware when PE = 0. This flag is only for controller mode, or for target mode when the SBC bit is set. |
| 6 | `TC` | r | Transfer complete (controller mode).<br>This flag is set by hardware when RELOAD = 0, AUTOEND = 0 and NBYTES data have been transferred. It is cleared by software when START bit or STOP bit is set. Cleared by hardware when PE = 0. |
| 5 | `STOPF` | r | STOP detection flag.<br>This flag is set by hardware when a STOP condition is detected on the bus and the peripheral is involved in this transfer: It is cleared by software by setting the STOPCF bit. Cleared by hardware when PE = 0. |
| 4 | `NACKF` | r | Not acknowledge received flag.<br>This flag is set by hardware when a NACK is received after a byte transmission. It is cleared by software by setting the NACKCF bit. Cleared by hardware when PE = 0. |
| 3 | `ADDR` | r | Address matched (target mode).<br>Set by hardware as soon as the received target address matched with one of the enabled target addresses. It is cleared by software by setting ADDRCF bit. Cleared by hardware when PE = 0. |
| 2 | `RXNE` | r | Receive data register not empty (receivers).<br>Set by hardware when the received data is copied into the I2C_RXDR register, and is ready to be read. It is cleared when I2C_RXDR is read. Cleared by hardware when PE = 0. |
| 1 | `TXIS` | rs | Transmit interrupt status (transmitters).<br>Set by hardware when the I2C_TXDR register is empty and the data to be transmitted must be written in the I2C_TXDR register. It is cleared when the next data to be sent is written in the I2C_TXDR register. This bit can be written to 1 by software only when NOSTRETCH = 1, to generate a TXIS event (interrupt if TXIE = 1 or DMA request if TXDMAEN = 1). Cleared by hardware when PE = 0. |
| 0 | `TXE` | rs | Transmit data register empty (transmitters).<br>Set by hardware when the I2C_TXDR register is empty. It is cleared when the next data to be sent is written in the I2C_TXDR register. This bit can be written to 1 by software in order to flush the transmit data register I2C_TXDR. Set by hardware when PE = 0. |

### I2C_ICR

Offset: `0x1C`. Reset: `0x0000 0000`. [RM0490 ch 25.9.8](../../stm32c0-ref-manual.pdf#page=739).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | `ALERTCF` | w | Alert flag clear.<br>Writing 1 to this bit clears the ALERT flag in the I2C_ISR register. On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. |
| 12 | `TIMOUTCF` | w | Timeout detection flag clear.<br>Writing 1 to this bit clears the TIMEOUT flag in the I2C_ISR register. On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. |
| 11 | `PECCF` | w | PEC error flag clear.<br>Writing 1 to this bit clears the PECERR flag in the I2C_ISR register. On the instances of the I2C peripheral that do not support the SMBus feature, this bit is reserved and forced by hardware to 0. |
| 10 | `OVRCF` | w | Overrun/underrun flag clear.<br>Writing 1 to this bit clears the OVR flag in the I2C_ISR register. |
| 9 | `ARLOCF` | w | Arbitration lost flag clear.<br>Writing 1 to this bit clears the ARLO flag in the I2C_ISR register. |
| 8 | `BERRCF` | w | Bus error flag clear.<br>Writing 1 to this bit clears the BERRF flag in the I2C_ISR register. |
| 7:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | `STOPCF` | w | STOP detection flag clear.<br>Writing 1 to this bit clears the STOPF flag in the I2C_ISR register. |
| 4 | `NACKCF` | w | Not acknowledge flag clear.<br>Writing 1 to this bit clears the NACKF flag in I2C_ISR register. |
| 3 | `ADDRCF` | w | Address matched flag clear.<br>Writing 1 to this bit clears the ADDR flag in the I2C_ISR register. Writing 1 to this bit also clears the START bit in the I2C_CR2 register. |
| 2:0 | Reserved | — | Reserved; preserve the reset value. |

### I2C_PECR

Offset: `0x20`. Reset: `0x0000 0000`. [RM0490 ch 25.9.9](../../stm32c0-ref-manual.pdf#page=740).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | Reserved | — | Reserved; preserve the reset value. |
| 7:0 | `PEC` | r | Packet error checking register.<br>This field contains the internal PEC when PECEN=1. The PEC is cleared by hardware when PE = 0. |

### I2C_RXDR

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 25.9.10](../../stm32c0-ref-manual.pdf#page=740).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | Reserved | — | Reserved; preserve the reset value. |
| 7:0 | `RXDATA` | r | 8-bit receive data.<br>Data byte received from the I²C-bus. |

### I2C_TXDR

Offset: `0x28`. Reset: `0x0000 0000`. [RM0490 ch 25.9.11](../../stm32c0-ref-manual.pdf#page=741).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | Reserved | — | Reserved; preserve the reset value. |
| 7:0 | `TXDATA` | rw | 8-bit transmit data.<br>Data byte to be transmitted to the I²C-bus These bits can be written only when TXE = 1. |

[Reference index](../README.md)
