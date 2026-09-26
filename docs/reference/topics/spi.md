# SPI1 and I2S1 — register reference

Base: SPI1 `0x40013000`, shared with I2S1. SPI2 is absent.
Configure the serial format while the peripheral is disabled. SPI and I2S configurations are listed separately; I2S uses I2SCFGR/I2SPR and different pin roles. Synchronous SPI through
a USART is covered in [USART](usart.md).

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [SPIx_CR1](#spix_cr1) | Select SPI role, clock format, baud divider and data direction. | ch 27.9.1 |
| [SPIx_CR2](#spix_cr2) | Configure frame size, FIFO threshold, NSS, interrupts and DMA. | ch 27.9.2 |
| [SPIx_SR](#spix_sr) | Read FIFO, busy and error status. | ch 27.9.3 |
| [SPIx_DR](#spix_dr) | Read received data or supply transmit data. | ch 27.9.4 |
| [SPIx_CRCPR](#spix_crcpr) | Set the SPI CRC polynomial. | ch 27.9.5 |
| [SPIx_RXCRCR](#spix_rxcrcr) | Read the receiver's calculated CRC. | ch 27.9.6 |
| [SPIx_TXCRCR](#spix_txcrcr) | Read the transmitter's calculated CRC. | ch 27.9.7 |
| [SPIx_I2SCFGR](#spix_i2scfgr) | Select I2S mode, audio standard and word/channel format. | ch 27.9.8 |
| [SPIx_I2SPR](#spix_i2spr) | Set the I2S clock divider and master-clock output. | ch 27.9.9 |

## Registers

### SPIx_CR1

Offset: `0x00`. Reset: `0x0000`. [RM0490 ch 27.9.1](../../stm32c0-ref-manual.pdf#page=876).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15 | `BIDIMODE` | rw | Bidirectional data mode enable.<br>`0`: 2-line unidirectional data mode selected<br>`1`: 1-line bidirectional data mode selected<br>Keep RXONLY bit clear when bidirectional mode is active. |
| 14 | `BIDIOE` | rw | Output enable in bidirectional mode.<br>`0`: Output disabled (receive-only mode)<br>`1`: Output enabled (transmit-only mode)<br>This bit combined with the BIDIMODE bit selects the direction of transfer in bidirectional mode. |
| 13 | `CRCEN` | rw | Hardware CRC calculation enable.<br>`0`: CRC calculation disabled<br>`1`: CRC calculation enabled<br>This bit should be written only when SPI is disabled (SPE = '0') for correct operation. |
| 12 | `CRCNEXT` | rw | Transmit CRC next.<br>`0`: Next transmit value is from Tx buffer.<br>`1`: Next transmit value is from Tx CRC register.<br>This bit has to be written as soon as the last data is written in the SPIx_DR register. |
| 11 | `CRCL` | rw | CRC length.<br>`0`: 8-bit CRC length<br>`1`: 16-bit CRC length<br>Software-controlled to select the CRC length. This bit should be written only when SPI is disabled (SPE = '0') for correct operation. |
| 10 | `RXONLY` | rw | Receive only mode enabled.<br>`0`: Full-duplex (Transmit and receive)<br>`1`: Output disabled (Receive-only mode)<br>Keep BIDIMODE bit clear when receive only mode is active.also useful in a multislave system in which this particular slave is not accessed, the output from the accessed slave is not corrupted. |
| 9 | `SSM` | rw | Software slave management.<br>`0`: Software slave management disabled<br>`1`: Software slave management enabled<br>When the SSM bit is set, the NSS pin input is replaced with the value from the SSI bit. |
| 8 | `SSI` | rw | Internal slave select.<br>This bit has an effect only when the SSM bit is set. The value of this bit is forced onto the NSS pin and the I/O value of the NSS pin is ignored. |
| 7 | `LSBFIRST` | rw | Frame format.<br>`0`: Data is transmitted / received with the MSB first<br>`1`: Data is transmitted / received with the LSB first<br>1. |
| 6 | `SPE` | rw | SPI enable.<br>`0`: Peripheral disabled<br>`1`: Peripheral enabled |
| 5:3 | `BR` | rw | Baud rate control.<br>`000`: FPCLK/2<br>`001`: FPCLK/4<br>`010`: FPCLK/8<br>`011`: FPCLK/16<br>`100`: FPCLK/32<br>`101`: FPCLK/64<br>`110`: FPCLK/128<br>`111`: FPCLK/256 |
| 2 | `MSTR` | rw | Master selection.<br>`0`: Slave configuration<br>`1`: Master configuration |
| 1 | `CPOL` | rw | Clock polarity.<br>`0`: CK to 0 when idle<br>`1`: CK to 1 when idle |
| 0 | `CPHA` | rw | Clock phase.<br>`0`: The first clock transition is the first data capture edge<br>`1`: The second clock transition is the first data capture edge |

### SPIx_CR2

Offset: `0x04`. Reset: `0x0700`. [RM0490 ch 27.9.2](../../stm32c0-ref-manual.pdf#page=878).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14 | `LDMA_TX` | rw | Last DMA transfer for transmission.<br>`0`: Number of data to transfer is even<br>`1`: Number of data to transfer is odd<br>Used in data packing mode, to define if the total number of data to transmit by DMA is odd or even. It has significance only if the TXDMAEN bit in the SPIx_CR2 register is set and if packing mode is used (data length =&lt; 8-bit and write access to SPIx_DR is 16-bit wide). It has to be written when the SPI is disabled (SPE = 0 in the SPIx_CR1 register). Refer to Procedure for disabling the SPI on page 842 if the CRCEN bit is set. |
| 13 | `LDMA_RX` | rw | Last DMA transfer for reception.<br>`0`: Number of data to transfer is even<br>`1`: Number of data to transfer is odd<br>Used in data packing mode, to define if the total number of data to receive by DMA is odd or even. It has significance only if the RXDMAEN bit in the SPIx_CR2 register is set and if packing mode is used (data length =&lt; 8-bit and write access to SPIx_DR is 16-bit wide). It has to be written when the SPI is disabled (SPE = 0 in the SPIx_CR1 register). Refer to Procedure for disabling the SPI on page 842 if the CRCEN bit is set. |
| 12 | `FRXTH` | rw | FIFO reception threshold.<br>`0`: RXNE event is generated if the FIFO level is greater than or equal to 1/2 (16-bit)<br>`1`: RXNE event is generated if the FIFO level is greater than or equal to 1/4 (8-bit)<br>Set the threshold of the RXFIFO that triggers an RXNE event |
| 11:8 | `DS` | rw | Data size.<br>`0000`: Not used<br>`0001`: Not used<br>`0010`: Not used<br>`0011`: 4-bit<br>`0100`: 5-bit<br>`0101`: 6-bit<br>`0110`: 7-bit<br>`0111`: 8-bit<br>`1000`: 9-bit<br>`1001`: 10-bit<br>`1010`: 11-bit<br>`1011`: 12-bit<br>`1100`: 13-bit<br>`1101`: 14-bit<br>`1110`: 15-bit<br>`1111`: 16-bit If software attempts to write one of the "Not used" values, they are forced to the value "0111" (8-bit)<br>These bits configure the data length for SPI transfers. |
| 7 | `TXEIE` | rw | Tx buffer empty interrupt enable.<br>`0`: TXE interrupt masked<br>`1`: TXE interrupt not masked. Used to generate an interrupt request when the TXE flag is set. |
| 6 | `RXNEIE` | rw | RX buffer not empty interrupt enable.<br>`0`: RXNE interrupt masked<br>`1`: RXNE interrupt not masked. Used to generate an interrupt request when the RXNE flag is set. |
| 5 | `ERRIE` | rw | Error interrupt enable.<br>`0`: Error interrupt is masked<br>`1`: Error interrupt is enabled<br>This bit controls the generation of an interrupt when an error condition occurs (CRCERR, OVR, MODF in SPI mode, FRE at TI mode and UDR, OVR, and FRE in I2S mode). |
| 4 | `FRF` | rw | Frame format.<br>`0`: SPI Motorola mode 1 SPI TI mode<br>This bit must be written only when the SPI is disabled (SPE=0). |
| 3 | `NSSP` | rw | NSS pulse management.<br>`0`: No NSS pulse<br>`1`: NSS pulse generated<br>Used in master mode only. it allows the SPI to generate an NSS pulse between two consecutive data when doing continuous transfers. It has no meaning if CPHA = '1', or FRF = '1'. 1. This bit must be written only when the SPI is disabled (SPE=0). 2. |
| 2 | `SSOE` | rw | SS output enable.<br>`0`: SS output is disabled in master mode and the SPI interface can work in multimaster configuration<br>`1`: SS output is enabled in master mode and when the SPI interface is enabled. The SPI interface cannot work in a multimaster environment. |
| 1 | `TXDMAEN` | rw | Tx buffer DMA enable.<br>`0`: Tx buffer DMA disabled<br>`1`: Tx buffer DMA enabled<br>When this bit is set, a DMA request is generated whenever the TXE flag is set. |
| 0 | `RXDMAEN` | rw | Rx buffer DMA enable.<br>`0`: Rx buffer DMA disabled<br>`1`: Rx buffer DMA enabled<br>When this bit is set, a DMA request is generated whenever the RXNE flag is set. |

### SPIx_SR

Offset: `0x08`. Reset: `0x0002`. [RM0490 ch 27.9.3](../../stm32c0-ref-manual.pdf#page=880).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:13 | Reserved | — | Reserved; preserve the reset value. |
| 12:11 | `FTLVL` | r | FIFO transmission level.<br>`00`: FIFO empty<br>`01`: 1/4 FIFO<br>`10`: 1/2 FIFO<br>`11`: FIFO full (considered as FULL when the FIFO threshold is greater than 1/2)<br>Set and cleared by hardware. |
| 10:9 | `FRLVL` | r | FIFO reception level.<br>`00`: FIFO empty<br>`01`: 1/4 FIFO<br>`10`: 1/2 FIFO<br>`11`: FIFO full<br>Set and cleared by hardware. Not used in I²S mode and in SPI receive-only mode while CRC calculation is enabled. |
| 8 | `FRE` | r | Frame format error.<br>`0`: No frame format error<br>`1`: A frame format error occurred<br>This flag is set by hardware and reset when SPIx_SR is read by software. |
| 7 | `BSY` | r | Busy flag.<br>`0`: SPI (or I2S) not busy<br>`1`: SPI (or I2S) is busy in communication or Tx buffer is not empty This flag is set and cleared by hardware.<br>The BSY flag must be used with caution: refer to ch 27.5.10: SPI status flags and Procedure for disabling the SPI on page 842. |
| 6 | `OVR` | r | Overrun flag.<br>`0`: No overrun occurred<br>`1`: Overrun occurred This flag is set by hardware and reset by a software sequence. Refer to I2S error flags on page 874 for the software sequence. |
| 5 | `MODF` | r | Mode fault.<br>`0`: No mode fault occurred<br>`1`: Mode fault occurred This flag is set by hardware and reset by a software sequence. Refer to ch : Mode fault (MODF) on page 852 for the software sequence. |
| 4 | `CRCERR` | rc_w0 | CRC error flag.<br>`0`: CRC value received matches the SPIx_RXCRCR value<br>`1`: CRC value received does not match the SPIx_RXCRCR value<br>This flag is set by hardware and cleared by software writing 0. |
| 3 | `UDR` | r | Underrun flag.<br>`0`: No underrun occurred<br>`1`: Underrun occurred This flag is set by hardware and reset by a software sequence. Refer to I2S error flags on page 874 for the software sequence. |
| 2 | `CHSIDE` | r | Channel side.<br>`0`: Channel Left has to be transmitted or has been received<br>`1`: Channel Right has to be transmitted or has been received |
| 1 | `TXE` | r | Transmit buffer empty.<br>`0`: Tx buffer not empty<br>`1`: Tx buffer empty |
| 0 | `RXNE` | r | Receive buffer not empty.<br>`0`: Rx buffer empty<br>`1`: Rx buffer not empty |

### SPIx_DR

Offset: `0x0C`. Reset: `0x0000`. [RM0490 ch 27.9.4](../../stm32c0-ref-manual.pdf#page=882).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `DR` | rw | Data register.<br>When the data register is read, RxFIFO is accessed while the write to data register accesses TxFIFO (See ch 27.5.9: Data transmission and reception procedures). Unused bits are ignored when writing to the register, and read as zero when the register is read. The Rx threshold setting must always correspond with the read access currently used. |

### SPIx_CRCPR

Offset: `0x10`. Reset: `0x0007`. [RM0490 ch 27.9.5](../../stm32c0-ref-manual.pdf#page=882).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `CRCPOLY` | rw | CRC polynomial register.<br>The CRC polynomial (0x0007) is the reset value of this register. The polynomial value should be odd only. |

### SPIx_RXCRCR

Offset: `0x14`. Reset: `0x0000`. [RM0490 ch 27.9.6](../../stm32c0-ref-manual.pdf#page=882).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `RXCRC` | r | Rx CRC register.<br>When CRC calculation is enabled, the RXCRC[15:0] bits contain the computed CRC value of the subsequently received bytes. This register is reset when the CRCEN bit in SPIx_CR1 register is written to 1. Only the 8 LSB bits are considered when the CRC frame format is set to be 8-bit length (CRCL bit in the SPIx_CR1 is cleared). A read to this register when the BSY Flag is set could return an incorrect value. |

### SPIx_TXCRCR

Offset: `0x18`. Reset: `0x0000`. [RM0490 ch 27.9.7](../../stm32c0-ref-manual.pdf#page=883).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `TXCRC` | r | Tx CRC register.<br>When CRC calculation is enabled, the TXCRC[7:0] bits contain the computed CRC value of the subsequently transmitted bytes. This register is reset when the CRCEN bit of SPIx_CR1 is written to 1. Only the 8 LSB bits are considered when the CRC frame format is set to be 8-bit length (CRCL bit in the SPIx_CR1 is cleared). A read to this register when the BSY flag is set could return an incorrect value. |

### SPIx_I2SCFGR

Offset: `0x1C`. Reset: `0x0000`. [RM0490 ch 27.9.8](../../stm32c0-ref-manual.pdf#page=883).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `ASTRTEN` | rw | Asynchronous start enable.<br>`0`: The Asynchronous start is disabled. When the I2S is enabled in slave mode, the hardware starts the transfer when the I2S clock is received and an appropriate transition is detected on the WS signal.<br>`1`: The Asynchronous start is enabled. When the I2S is enabled in slave mode, the hardware starts the transfer when the I2S clock is received and the appropriate level is detected on the WS signal.<br>Please refer to ch 27.7.3: Start-up description for additional information. |
| 11 | `I2SMOD` | rw | I2S mode selection.<br>`0`: SPI mode is selected<br>`1`: I2S mode is selected |
| 10 | `I2SE` | rw | I2S enable.<br>`0`: I2S peripheral is disabled<br>`1`: I2S peripheral is enabled |
| 9:8 | `I2SCFG` | rw | I2S configuration mode.<br>`00`: Slave - transmit<br>`01`: Slave - receive<br>`10`: Master - transmit<br>`11`: Master - receive |
| 7 | `PCMSYNC` | rw | PCM frame synchronization.<br>`0`: Short frame synchronization<br>`1`: Long frame synchronization<br>This bit has a meaning only if I2SSTD = 11 (PCM standard is used). |
| 6 | Reserved | — | Reserved; preserve the reset value. |
| 5:4 | `I2SSTD` | rw | I2S standard selection.<br>`00`: I2S Philips standard<br>`01`: MSB justified standard (left justified)<br>`10`: LSB justified standard (right justified)<br>`11`: PCM standard For more details on I2S standards, refer to ch 27.7.2 on page 858 |
| 3 | `CKPOL` | rw | Inactive state clock polarity.<br>`0`: I2S clock inactive state is low level<br>`1`: I2S clock inactive state is high level |
| 2:1 | `DATLEN` | rw | Data length to be transferred.<br>`00`: 16-bit data length<br>`01`: 24-bit data length<br>`10`: 32-bit data length<br>`11`: Not allowed |
| 0 | `CHLEN` | rw | Channel length (number of bits per audio channel).<br>`0`: 16-bit wide<br>`1`: 32-bit wide The bit write operation has a meaning only if DATLEN = 00 otherwise the channel length is fixed to 32-bit by hardware whatever the value filled in. |

### SPIx_I2SPR

Offset: `0x20`. Reset: `0x0002`. [RM0490 ch 27.9.9](../../stm32c0-ref-manual.pdf#page=885).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `MCKOE` | rw | Master clock output enable.<br>`0`: Master clock output is disabled<br>`1`: Master clock output is enabled<br>It is used only when the I2S is in master mode. |
| 8 | `ODD` | rw | Odd factor for the prescaler.<br>`0`: Real divider value is = I2SDIV *2<br>`1`: Real divider value is = (I2SDIV * 2) + 1 Refer to ch 27.7.3 on page 865.<br>It is used only when the I2S is in master mode. |
| 7:0 | `I2SDIV` | rw | I2S linear prescaler.<br>I2SDIV [7:0] = 0 or I2SDIV [7:0] = 1 are forbidden values. They are used only when the I2S is in master mode. |

[Reference index](../README.md)
