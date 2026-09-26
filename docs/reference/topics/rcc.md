# Reset and clocks — register reference

Base: `0x40021000`. C011 has HSI48, HSE, LSI and LSE; HSIUSB48 and CRS are
absent. Power-on `RCC_CR` is `0x00001540`, with HSI48 divided by 4 for initial
12 MHz HSISYS. Other resets preserve HSEBYP. Coordinate Flash latency with clock
changes and wait for the selected source to become ready.

Timer clocks are PCLK for APB prescaler 1, otherwise 2 × PCLK. Peripheral kernel
clocks may use independent sources. Clock/reset bits for absent C011 blocks are reserved.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [RCC_CR](#rcc_cr) | Enable oscillators and select HSI clock dividers. | ch 6.4.1 |
| [RCC_ICSCR](#rcc_icscr) | Read factory HSI calibration and adjust frequency trimming. | ch 6.4.2 |
| [RCC_CFGR](#rcc_cfgr) | Select system, bus and clock-output sources and dividers. | ch 6.4.3 |
| [RCC_CRRCR](#rcc_crrcr) | Reserved on C011; retained to show the family register layout. | ch 6.4.4 |
| [RCC_CIER](#rcc_cier) | Enable oscillator-ready interrupts. | ch 6.4.5 |
| [RCC_CIFR](#rcc_cifr) | Read oscillator-ready and clock-security interrupt flags. | ch 6.4.6 |
| [RCC_CICR](#rcc_cicr) | Clear clock interrupt flags. | ch 6.4.7 |
| [RCC_IOPRSTR](#rcc_ioprstr) | Reset GPIO peripheral blocks. | ch 6.4.8 |
| [RCC_AHBRSTR](#rcc_ahbrstr) | Reset AHB peripheral blocks. | ch 6.4.9 |
| [RCC_APBRSTR1](#rcc_apbrstr1) | Reset peripherals on APB reset bank 1. | ch 6.4.10 |
| [RCC_APBRSTR2](#rcc_apbrstr2) | Reset peripherals on APB reset bank 2. | ch 6.4.11 |
| [RCC_IOPENR](#rcc_iopenr) | Enable GPIO port clocks. | ch 6.4.12 |
| [RCC_AHBENR](#rcc_ahbenr) | Enable AHB peripheral clocks. | ch 6.4.13 |
| [RCC_APBENR1](#rcc_apbenr1) | Enable peripheral clocks in APB bank 1. | ch 6.4.14 |
| [RCC_APBENR2](#rcc_apbenr2) | Enable peripheral clocks in APB bank 2. | ch 6.4.15 |
| [RCC_IOPSMENR](#rcc_iopsmenr) | Select GPIO clocks retained during Sleep. | ch 6.4.16 |
| [RCC_AHBSMENR](#rcc_ahbsmenr) | Select AHB peripheral clocks retained during Sleep. | ch 6.4.17 |
| [RCC_APBSMENR1](#rcc_apbsmenr1) | Select Sleep clocks for APB bank 1. | ch 6.4.18 |
| [RCC_APBSMENR2](#rcc_apbsmenr2) | Select Sleep clocks for APB bank 2. | ch 6.4.19 |
| [RCC_CCIPR](#rcc_ccipr) | Select independent peripheral kernel clocks. | ch 6.4.20 |
| [RCC_CCIPR2](#rcc_ccipr2) | Reserved on C011; retained to show the family register layout. | ch 6.4.21 |
| [RCC_CSR1](#rcc_csr1) | Control low-speed oscillators, RTC clocking and low-speed output. | ch 6.4.22 |
| [RCC_CSR2](#rcc_csr2) | Read reset causes and clear reset flags. | ch 6.4.23 |

## Registers

### RCC_CR

Offset: `0x00`. Reset: `0x0000 1540`. [RM0490 ch 6.4.1](../../stm32c0-ref-manual.pdf#page=133).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | Reserved | — | Reserved on C011 (family field `HSIUSB48RDY`); preserve the reset value. |
| 22 | Reserved | — | Reserved on C011 (family field `HSIUSB48ON`); preserve the reset value. |
| 21:20 | Reserved | — | Reserved; preserve the reset value. |
| 19 | `CSSON` | rs | `0`: clock security off; write `1` to enable HSE failure monitoring once HSE is ready. The enable clears on reset. |
| 18 | `HSEBYP` | rw | `0`: crystal/resonator oscillator; `1`: external clock bypass. Change only with HSE disabled; HSEON still enables the bypassed clock. |
| 17 | `HSERDY` | r | `0`: HSE not ready; `1`: stable. After HSEON is cleared, ready falls after six HSE cycles. |
| 16 | `HSEON` | rw | `0`: request HSE off; `1`: enable HSE. Cannot turn it off while it supplies the system clock. Hardware disables it on entry to Stop/Standby/Shutdown. |
| 15:14 | Reserved | — | Reserved; preserve the reset value. |
| 13:11 | `HSIDIV` | rw | HSISYS divider from HSI48: encodings `000`–`111` mean /1, /2, /4, /8, /16, /32, /64, /128 respectively; reset selects /4. |
| 10 | `HSIRDY` | r | `0`: HSI48 not ready; `1`: stable. After HSION is cleared, ready falls after six HSI48 cycles. |
| 9 | `HSIKERON` | rw | `0`: HSI48 follows HSION; `1`: keep HSI48 active in Run/Stop for USART1, USART2 and I2C1 kernel clocks. |
| 8 | `HSION` | rw | `0`: request HSI48 off; `1`: on. Hardware overrides software while HSI supplies SYSCLK, during low-power transitions and on HSE-failure fallback. |
| 7:5 | `HSIKERDIV` | rw | HSIKER divider from HSI48: values 0–7 mean /1–/8; reset selects /3. |
| 4:2 | Reserved | — | Reserved on C011 (family field `SYSDIV`); preserve the reset value. |
| 1:0 | Reserved | — | Reserved; preserve the reset value. |

### RCC_ICSCR

Offset: `0x04`. Reset: `0x0000 40XX`. [RM0490 ch 6.4.2](../../stm32c0-ref-manual.pdf#page=135).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:15 | Reserved | — | Reserved; preserve the reset value. |
| 14:8 | `HSITRIM` | rw | HSI48 clock trimming.<br>The value of this bitfield contributes to the HSICAL[7:0] bitfield value. It allows HSI48 clock frequency user trimming. The HSI48 frequency accuracy as stated in the device datasheet applies when this bitfield is left at its reset value. |
| 7:0 | `HSICAL` | r | HSI48 clock calibration.<br>This bitfield directly acts on the HSI48 clock frequency. Its value is a sum of an internal factory-programmed number and the value of the HSITRIM[6:0] bitfield. In the factory, the internal number is set to calibrate the HSI48 clock frequency to 48 MHz (with HSITRIM[6:0] left at its reset value). Refer to the device datasheet for HSI48 calibration accuracy and for the frequency trimming granularity. The trimming effect presents discontinuities at HSICAL[7:0] multiples of 64. |

### RCC_CFGR

Offset: `0x08`. Reset: `0x0000 0000`. [RM0490 ch 6.4.3](../../stm32c0-ref-manual.pdf#page=136).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | Reserved | — | Reserved on C011 (family `MCOPRE[3]`); keep clear. |
| 30:28 | `MCOPRE` | rw | Clock divider: `000` /1, `001` /2, `010` /4, `011` /8, `100` /16, `101` /32, `110` /64, `111` /128. Set before enabling the output. |
| 27 | Reserved | — | Reserved on C011 (family `MCOSEL[3]`); keep clear. |
| 26:24 | `MCOSEL` | rw | Clock selection: `000` off, `001` SYSCLK, `010` reserved, `011` HSI48, `100` HSE, `101` reserved, `110` LSI, `111` LSE. Switching may produce shortened output cycles. |
| 23 | Reserved | — | Reserved on C011 (family `MCO2PRE[3]`); keep clear. |
| 22:20 | `MCO2PRE` | rw | Clock divider: `000` /1, `001` /2, `010` /4, `011` /8, `100` /16, `101` /32, `110` /64, `111` /128. Set before enabling the output. |
| 19 | Reserved | — | Reserved on C011 (family `MCO2SEL[3]`); keep clear. |
| 18:16 | `MCO2SEL` | rw | Clock selection: `000` off, `001` SYSCLK, `010` reserved, `011` HSI48, `100` HSE, `101` reserved, `110` LSI, `111` LSE. Switching may produce shortened output cycles. |
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14:12 | `PPRE` | rw | APB divider from HCLK: `0xx` /1; `100` /2; `101` /4; `110` /8; `111` /16. |
| 11:8 | `HPRE` | rw | AHB divider from SYSCLK: `0xxx` /1; `1000` /2; `1001` /4; `1010` /8; `1011` /16; `1100` /64; `1101` /128; `1110` /256; `1111` /512. |
| 7:6 | Reserved | — | Reserved; preserve the reset value. |
| 5:3 | `SWS` | r | Actual SYSCLK source: `000` HSISYS; `001` HSE; `011` LSI; `100` LSE. Other encodings are reserved on C011. Poll this after requesting a switch. |
| 2:0 | `SW` | rw | Requested SYSCLK source: `000` HSISYS; `001` HSE; `011` LSI; `100` LSE. Other encodings are reserved on C011. Hardware returns to HSISYS after deep-sleep exit or an HSE failure while HSE supplies SYSCLK. |

### RCC_CRRCR

Offset: `0x14`. Reset: `0b0000 0000 0000 0000 0000 000X XXXX XXXX`. [RM0490 ch 6.4.4](../../stm32c0-ref-manual.pdf#page=139).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### RCC_CIER

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 6.4.5](../../stm32c0-ref-manual.pdf#page=139).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `HSERDYIE` | rw | HSE ready interrupt enable.<br>`0`: Disable<br>`1`: Enable<br>Software-controlled to enable/disable interrupt caused by the HSE oscillator stabilization: |
| 3 | `HSIRDYIE` | rw | HSI48 ready interrupt enable.<br>`0`: Disable<br>`1`: Enable<br>Software-controlled to enable/disable interrupt caused by the HSI48 oscillator stabilization: |
| 2 | Reserved | — | Reserved on C011 (family field `HSIUSB48RDYIE`); preserve the reset value. |
| 1 | `LSERDYIE` | rw | LSE ready interrupt enable.<br>`0`: Disable<br>`1`: Enable<br>Software-controlled to enable/disable interrupt caused by the LSE oscillator stabilization: |
| 0 | `LSIRDYIE` | rw | LSI ready interrupt enable.<br>`0`: Disable<br>`1`: Enable<br>Software-controlled to enable/disable interrupt caused by the LSI oscillator stabilization: |

### RCC_CIFR

Offset: `0x1C`. Reset: `0x0000 0000`. [RM0490 ch 6.4.6](../../stm32c0-ref-manual.pdf#page=140).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `LSECSSF` | r | LSE clock security system interrupt flag.<br>`0`: Interrupt not pending<br>`1`: Interrupt pending<br>This flag indicates a pending interrupt upon LSE clock failure. |
| 8 | `CSSF` | r | HSE clock security system interrupt flag.<br>`0`: Interrupt not pending<br>`1`: Interrupt pending<br>This flag indicates a pending interrupt upon HSE clock failure. |
| 7:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `HSERDYF` | r | HSE ready interrupt flag.<br>`0`: Interrupt not pending<br>`1`: Interrupt pending<br>This flag indicates a pending interrupt upon HSE clock getting ready. Set by hardware when the HSE clock becomes stable and HSERDYIE is set. |
| 3 | `HSIRDYF` | r | HSI48 ready interrupt flag.<br>`0`: Interrupt not pending<br>`1`: Interrupt pending<br>This flag indicates a pending interrupt upon HSI48 clock getting ready. Set by hardware when the HSI48 clock becomes stable and HSIRDYIE is set in response to setting the HSION (refer to RCC clock control register (RCC_CR)). When HSION is not set but the HSI48 oscillator is enabled by the peripheral through a clock request, this bit is not set and no interrupt is generated. |
| 2 | Reserved | — | Reserved on C011 (family field `HSIUSB48RDYF`); preserve the reset value. |
| 1 | `LSERDYF` | r | LSE ready interrupt flag.<br>`0`: Interrupt not pending<br>`1`: Interrupt pending<br>This flag indicates a pending interrupt upon LSE clock getting ready. Set by hardware when the LSE clock becomes stable and LSERDYIE is set. |
| 0 | `LSIRDYF` | r | LSI ready interrupt flag.<br>`0`: Interrupt not pending<br>`1`: Interrupt pending<br>This flag indicates a pending interrupt upon LSI clock getting ready. Set by hardware when the LSI clock becomes stable and LSIRDYIE is set. |

### RCC_CICR

Offset: `0x20`. Reset: `0x0000 0000`. [RM0490 ch 6.4.7](../../stm32c0-ref-manual.pdf#page=142).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `LSECSSC` | w | LSE Clock security system interrupt clear.<br>`0`: No effect<br>`1`: Clear LSECSSF flag<br>Set by software to clear the LSECSSF flag. |
| 8 | `CSSC` | w | Clock security system interrupt clear.<br>`0`: No effect<br>`1`: Clear CSSF flag<br>Set by software to clear the HSECSSF flag. |
| 7:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `HSERDYC` | w | HSE ready interrupt clear.<br>`0`: No effect<br>`1`: Clear HSERDYF flag<br>Set by software to clear the HSERDYF flag. |
| 3 | `HSIRDYC` | w | HSI48 ready interrupt clear.<br>`0`: No effect<br>`1`: Clear HSIRDYF flag<br>Set software to clear the HSIRDYF flag. |
| 2 | Reserved | — | Reserved on C011 (family field `HSIUSB48RDYC`); preserve the reset value. |
| 1 | `LSERDYC` | w | LSE ready interrupt clear.<br>`0`: No effect<br>`1`: Clear LSERDYF flag<br>Set by software to clear the LSERDYF flag. |
| 0 | `LSIRDYC` | w | LSI ready interrupt clear.<br>`0`: No effect<br>`1`: Clear LSIRDYF flag<br>Set by software to clear the LSIRDYF flag. |

### RCC_IOPRSTR

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 6.4.8](../../stm32c0-ref-manual.pdf#page=143).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | `GPIOFRST` | rw | I/O port F reset.<br>`0`: No effect<br>`1`: Reset I/O port F |
| 4 | Reserved | — | Reserved; preserve the reset value. |
| 3 | Reserved | — | Reserved on C011 (family field `GPIODRST`); preserve the reset value. |
| 2 | Reserved | — | Reserved on C011 (family field `GPIOCRST`); preserve the reset value. |
| 1 | `GPIOBRST` | rw | I/O port B reset.<br>`0`: No effect<br>`1`: Reset I/O port B |
| 0 | `GPIOARST` | rw | I/O port A reset.<br>`0`: No effect<br>`1`: Reset I/O port A |

### RCC_AHBRSTR

Offset: `0x28`. Reset: `0x0000 0000`. [RM0490 ch 6.4.9](../../stm32c0-ref-manual.pdf#page=144).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | Reserved | — | Reserved on C011 (family field `CRCRST`); preserve the reset value. |
| 11:9 | Reserved | — | Reserved; preserve the reset value. |
| 8 | `FLASHRST` | rw | Flash memory interface reset.<br>`0`: No effect<br>`1`: Reset flash memory interface This bit can only be set when the flash memory is in power down mode. |
| 7:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `DMA1RST` | rw | DMA1 and DMAMUX reset.<br>`0`: No effect<br>`1`: Reset DMA1 and DMAMUX |

### RCC_APBRSTR1

Offset: `0x2C`. Reset: `0x0000 0000`. [RM0490 ch 6.4.10](../../stm32c0-ref-manual.pdf#page=144).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:29 | Reserved | — | Reserved; preserve the reset value. |
| 28 | `PWRRST` | rw | Power interface reset.<br>`0`: No effect<br>`1`: Reset PWR |
| 27 | `DBGRST` | rw | Debug support reset.<br>`0`: No effect<br>`1`: Reset DBG |
| 26:23 | Reserved | — | Reserved; preserve the reset value. |
| 22 | Reserved | — | Reserved on C011 (family field `I2C2RST`); preserve the reset value. |
| 21 | `I2C1RST` | rw | I2C1 reset.<br>`0`: No effect<br>`1`: Reset I2C1 |
| 20 | Reserved | — | Reserved; preserve the reset value. |
| 19 | Reserved | — | Reserved on C011 (family field `USART4RST`); preserve the reset value. |
| 18 | Reserved | — | Reserved on C011 (family field `USART3RST`); preserve the reset value. |
| 17 | `USART2RST` | rw | USART2 reset.<br>`0`: No effect<br>`1`: Reset USART2 |
| 16 | Reserved | — | Reserved on C011 (family field `CRSRST`); preserve the reset value. |
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14 | Reserved | — | Reserved on C011 (family field `SPI2RST`); preserve the reset value. |
| 13 | Reserved | — | Reserved on C011 (family field `USBRST`); preserve the reset value. |
| 12 | Reserved | — | Reserved on C011 (family field `FDCAN1RST`); preserve the reset value. |
| 11:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `TIM3RST` | rw | TIM3 timer reset.<br>`0`: No effect<br>`1`: Reset TIM3 |
| 0 | Reserved | — | Reserved on C011 (family field `TIM2RST`); preserve the reset value. |

### RCC_APBRSTR2

Offset: `0x30`. Reset: `0x0000 0000`. [RM0490 ch 6.4.11](../../stm32c0-ref-manual.pdf#page=146).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:21 | Reserved | — | Reserved; preserve the reset value. |
| 20 | Reserved | — | Reserved on C011 (family field `ADCRST`); preserve the reset value. |
| 19 | Reserved | — | Reserved; preserve the reset value. |
| 18 | `TIM17RST` | rw | TIM16 timer reset.<br>`0`: No effect<br>`1`: Reset TIM17 timer |
| 17 | `TIM16RST` | rw | TIM16 timer reset.<br>`0`: No effect<br>`1`: Reset TIM16 timer |
| 16 | Reserved | — | Reserved on C011 (family field `TIM15RST`); preserve the reset value. |
| 15 | `TIM14RST` | rw | TIM14 timer reset.<br>`0`: No effect<br>`1`: Reset TIM14 timer |
| 14 | `USART1RST` | rw | USART1 reset.<br>`0`: No effect<br>`1`: Reset USART1 |
| 13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `SPI1RST` | rw | SPI1 reset.<br>`0`: No effect<br>`1`: Reset SPI1 |
| 11 | `TIM1RST` | rw | TIM1 timer reset.<br>`0`: No effect<br>`1`: Reset TIM1 timer |
| 10:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `SYSCFGRST` | rw | SYSCFG reset.<br>`0`: No effect<br>`1`: Reset SYSCFG |

### RCC_IOPENR

Offset: `0x34`. Reset: `0x0000 0000`. [RM0490 ch 6.4.12](../../stm32c0-ref-manual.pdf#page=147).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | `GPIOFEN` | rw | I/O port F clock enable.<br>`0`: Disable<br>`1`: Enable |
| 4 | Reserved | — | Reserved; preserve the reset value. |
| 3 | Reserved | — | Reserved on C011 (family field `GPIODEN`); preserve the reset value. |
| 2 | `GPIOCEN` | rw | I/O port C clock enable.<br>`0`: Disable<br>`1`: Enable |
| 1 | `GPIOBEN` | rw | I/O port B clock enable.<br>`0`: Disable<br>`1`: Enable |
| 0 | `GPIOAEN` | rw | I/O port A clock enable.<br>`0`: Disable<br>`1`: Enable |

### RCC_AHBENR

Offset: `0x38`. Reset: `0x0000 0100`. [RM0490 ch 6.4.13](../../stm32c0-ref-manual.pdf#page=148).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `CRCEN` | rw | CRC clock enable.<br>`0`: Disable<br>`1`: Enable |
| 11:9 | Reserved | — | Reserved; preserve the reset value. |
| 8 | `FLASHEN` | rw | Flash memory interface clock enable.<br>`0`: Disable<br>`1`: Enable This bit can only be cleared when the flash memory is in power down mode. |
| 7:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `DMA1EN` | rw | DMA1 and DMAMUX clock enable.<br>`0`: Disable<br>`1`: Enable DMAMUX is enabled as long as at least one DMA peripheral is enabled. |

### RCC_APBENR1

Offset: `0x3C`. Reset: `0x0000 0000`. [RM0490 ch 6.4.14](../../stm32c0-ref-manual.pdf#page=149).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:29 | Reserved | — | Reserved; preserve the reset value. |
| 28 | `PWREN` | rw | Power interface clock enable.<br>`0`: Disable<br>`1`: Enable |
| 27 | `DBGEN` | rw | Debug support clock enable.<br>`0`: Disable<br>`1`: Enable |
| 26:23 | Reserved | — | Reserved; preserve the reset value. |
| 22 | Reserved | — | Reserved on C011 (family field `I2C2EN`); preserve the reset value. |
| 21 | `I2C1EN` | rw | I2C1 clock enable.<br>`0`: Disable<br>`1`: Enable |
| 20 | Reserved | — | Reserved; preserve the reset value. |
| 19 | Reserved | — | Reserved on C011 (family field `USART4EN`); preserve the reset value. |
| 18 | Reserved | — | Reserved on C011 (family field `USART3EN`); preserve the reset value. |
| 17 | `USART2EN` | rw | USART2 clock enable.<br>`0`: Disable<br>`1`: Enable |
| 16 | Reserved | — | Reserved on C011 (family field `CRSEN`); preserve the reset value. |
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14 | Reserved | — | Reserved on C011 (family field `SPI2EN`); preserve the reset value. |
| 13 | Reserved | — | Reserved on C011 (family field `USBEN`); preserve the reset value. |
| 12 | Reserved | — | Reserved on C011 (family field `FDCAN1EN`); preserve the reset value. |
| 11 | `WWDGEN` | rw | WWDG clock enable.<br>`0`: Disable<br>`1`: Enable This bit can also be set by hardware if the WWDG_SW option bit is 0.<br>Set by software to enable the window watchdog clock. Cleared by hardware system reset |
| 10 | `RTCAPBEN` | rw | RTC APB clock enable.<br>`0`: Disable<br>`1`: Enable |
| 9:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `TIM3EN` | rw | TIM3 timer clock enable.<br>`0`: Disable<br>`1`: Enable |
| 0 | Reserved | — | Reserved on C011 (family field `TIM2EN`); preserve the reset value. |

### RCC_APBENR2

Offset: `0x40`. Reset: `0x0000 0000`. [RM0490 ch 6.4.15](../../stm32c0-ref-manual.pdf#page=151).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:21 | Reserved | — | Reserved; preserve the reset value. |
| 20 | `ADCEN` | rw | ADC clock enable.<br>`0`: Disable<br>`1`: Enable |
| 19 | Reserved | — | Reserved; preserve the reset value. |
| 18 | `TIM17EN` | rw | TIM16 timer clock enable.<br>`0`: Disable<br>`1`: Enable |
| 17 | `TIM16EN` | rw | TIM16 timer clock enable.<br>`0`: Disable<br>`1`: Enable |
| 16 | Reserved | — | Reserved on C011 (family field `TIM15EN`); preserve the reset value. |
| 15 | `TIM14EN` | rw | TIM14 timer clock enable.<br>`0`: Disable<br>`1`: Enable |
| 14 | `USART1EN` | rw | USART1 clock enable.<br>`0`: Disable<br>`1`: Enable |
| 13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `SPI1EN` | rw | SPI1 clock enable.<br>`0`: Disable<br>`1`: Enable |
| 11 | `TIM1EN` | rw | TIM1 timer clock enable.<br>`0`: Disable<br>`1`: Enable |
| 10:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `SYSCFGEN` | rw | SYSCFG clock enable.<br>`0`: Disable<br>`1`: Enable |

### RCC_IOPSMENR

Offset: `0x44`. Reset: `0x0000 002F`. [RM0490 ch 6.4.16](../../stm32c0-ref-manual.pdf#page=153).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | `GPIOFSMEN` | rw | I/O port F clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 4 | Reserved | — | Reserved; preserve the reset value. |
| 3 | Reserved | — | Reserved on C011 (family field `GPIODSMEN`); preserve the reset value. |
| 2 | `GPIOCSMEN` | rw | I/O port C clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 1 | `GPIOBSMEN` | rw | I/O port B clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 0 | `GPIOASMEN` | rw | I/O port A clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |

### RCC_AHBSMENR

Offset: `0x48`. Reset: `0x0000 1301`. [RM0490 ch 6.4.17](../../stm32c0-ref-manual.pdf#page=154).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `CRCSMEN` | rw | CRC clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 11:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `SRAMSMEN` | rw | SRAM clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 8 | `FLASHSMEN` | rw | Flash memory interface clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable This bit can be activated only when the flash memory is in power down mode. |
| 7:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `DMA1SMEN` | rw | DMA1 and DMAMUX clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable Clock to DMAMUX during Sleep mode is enabled as long as the clock in Sleep mode is enabled to at least one DMA peripheral. |

### RCC_APBSMENR1

Offset: `0x4C`. Reset: `0x186F 7C03`. [RM0490 ch 6.4.18](../../stm32c0-ref-manual.pdf#page=154).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:29 | Reserved | — | Reserved; preserve the reset value. |
| 28 | `PWRSMEN` | rw | Power interface clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 27 | `DBGSMEN` | rw | Debug support clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 26:23 | Reserved | — | Reserved; preserve the reset value. |
| 22 | Reserved | — | Reserved on C011 (family field `I2C2SMEN`); preserve the reset value. |
| 21 | `I2C1SMEN` | rw | I2C1 clock enable during Sleep and Stop modes.<br>`0`: Disable<br>`1`: Enable |
| 20 | Reserved | — | Reserved; preserve the reset value. |
| 19 | Reserved | — | Reserved on C011 (family field `USART4SMEN`); preserve the reset value. |
| 18 | Reserved | — | Reserved on C011 (family field `USART3SMEN`); preserve the reset value. |
| 17 | `USART2SMEN` | rw | USART2 clock enable during Sleep and Stop modes.<br>`0`: Disable<br>`1`: Enable |
| 16 | Reserved | — | Reserved on C011 (family field `CRSSMEN`); preserve the reset value. |
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14 | Reserved | — | Reserved on C011 (family field `SPI2SMEN`); preserve the reset value. |
| 13 | Reserved | — | Reserved on C011 (family field `USBSMEN`); preserve the reset value. |
| 12 | Reserved | — | Reserved on C011 (family field `FDCAN1SMEN`); preserve the reset value. |
| 11 | `WWDGSMEN` | rw | WWDG clock enable during Sleep and Stop modes.<br>`0`: Disable<br>`1`: Enable |
| 10 | `RTCAPBSMEN` | rw | RTC APB clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 9:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `TIM3SMEN` | rw | TIM3 timer clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 0 | Reserved | — | Reserved on C011 (family field `TIM2SMEN`); preserve the reset value. |

### RCC_APBSMENR2

Offset: `0x50`. Reset: `0x0017 D801`. [RM0490 ch 6.4.19](../../stm32c0-ref-manual.pdf#page=157).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:21 | Reserved | — | Reserved; preserve the reset value. |
| 20 | `ADCSMEN` | rw | ADC clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 19 | Reserved | — | Reserved; preserve the reset value. |
| 18 | `TIM17SMEN` | rw | TIM16 timer clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 17 | `TIM16SMEN` | rw | TIM16 timer clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 16 | Reserved | — | Reserved on C011 (family field `TIM15SMEN`); preserve the reset value. |
| 15 | `TIM14SMEN` | rw | TIM14 timer clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 14 | `USART1SMEN` | rw | USART1 clock enable during Sleep and Stop modes.<br>`0`: Disable<br>`1`: Enable |
| 13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `SPI1SMEN` | rw | SPI1 clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 11 | `TIM1SMEN` | rw | TIM1 timer clock enable during Sleep mode.<br>`0`: Disable<br>`1`: Enable |
| 10:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `SYSCFGSMEN` | rw | SYSCFG clock enable during Sleep and Stop modes.<br>`0`: Disable<br>`1`: Enable |

### RCC_CCIPR

Offset: `0x54`. Reset: `0x0000 0000`. [RM0490 ch 6.4.20](../../stm32c0-ref-manual.pdf#page=158).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `ADCSEL` | rw | ADCs clock source selection.<br>`00`: System clock<br>`01`: Reserved<br>`10`: HSIKER<br>`11`: Reserved<br>This bitfield is controlled by software to select the asynchronous clock source for ADC: |
| 29:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:14 | `I2S1SEL` | rw | I2S1 clock source selection.<br>`00`: SYSCLK<br>`01`: Reserved<br>`10`: HSIKER<br>`11`: I2S_CKIN |
| 13:12 | `I2C1SEL` | rw | I2C1 clock source selection.<br>`00`: PCLK<br>`01`: SYSCLK<br>`10`: HSIKER<br>`11`: Reserved |
| 11:10 | Reserved | — | Reserved; preserve the reset value. |
| 9:8 | Reserved | — | Reserved on C011 (family field `FDCAN1SEL`); preserve the reset value. |
| 7:2 | Reserved | — | Reserved; preserve the reset value. |
| 1:0 | `USART1SEL` | rw | USART1 clock source selection.<br>`00`: PCLK<br>`01`: SYSCLK<br>`10`: HSIKER<br>`11`: LSE |

### RCC_CCIPR2

Offset: `0x58`. Reset: `0x0000 0000`. [RM0490 ch 6.4.21](../../stm32c0-ref-manual.pdf#page=159).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | Reserved | — | Reserved on STM32C011; this family register belongs to other C0 variants. |

### RCC_CSR1

Offset: `0x5C`. Reset: `0x0000 0000`. [RM0490 ch 6.4.22](../../stm32c0-ref-manual.pdf#page=159).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:26 | Reserved | — | Reserved; preserve the reset value. |
| 25 | `LSCOSEL` | rw | Low-speed clock output selection.<br>`0`: LSI<br>`1`: LSE<br>Software-controlled to select the low-speed output clock: |
| 24 | `LSCOEN` | rw | Low-speed clock output (LSCO) enable.<br>`0`: Disable<br>`1`: Enable |
| 23:17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | Reserved | — | Reserved on C011 (family field `RTCRST`); preserve the reset value. |
| 15 | `RTCEN` | rw | RTC clock enable.<br>`0`: Disable<br>`1`: Enable<br>The bit enables clock to RTC. |
| 14:10 | Reserved | — | Reserved; preserve the reset value. |
| 9:8 | `RTCSEL` | rw | RTC clock source selection.<br>`00`: No clock<br>`01`: LSE<br>`10`: LSI<br>`11`: HSE divided by 32 Once the RTC clock source is selected, it cannot be changed anymore unless the RTC domain is reset, or unless a failure is detected on LSE (LSECSSD is set). The RTCRST bit can be used to reset this bitfield to 00.<br>Set by software to select the clock source for the RTC as follows: |
| 7 | Reserved | — | Reserved; preserve the reset value. |
| 6 | `LSECSSD` | r | CSS on LSE failure Detection.<br>`0`: No failure detected<br>`1`: Failure detected<br>Set by hardware to indicate when a failure is detected by the clock security system on the external 32 kHz oscillator (LSE): |
| 5 | `LSECSSON` | rw | CSS on LSE enable.<br>`0`: Disable<br>`1`: Enable LSECSSON must be enabled after the LSE oscillator is enabled (LSEON bit enabled) and ready (LSERDY flag set by hardware), and after the RTCSEL bit is selected. Once enabled, this bit cannot be disabled, except after a LSE failure detection (LSECSSD =1). In that case the software must disable the LSECSSON bit.<br>Set by software to enable the clock security system on LSE (32 kHz) oscillator as follows: |
| 4 | Reserved | — | Reserved; preserve the reset value. |
| 3 | `LSEDRV` | rw | LSE oscillator drive capability.<br>`0`: Medium-high driving capability<br>`1`: High driving capability Applicable when the LSE oscillator is in Xtal mode, as opposed to bypass mode.<br>Set by software to select the LSE oscillator drive capability as follows: |
| 2 | `LSEBYP` | rw | LSE oscillator bypass.<br>`0`: Not bypassed<br>`1`: Bypassed This bit can be written only when the external 32 kHz oscillator is disabled (LSEON=0 and LSERDY=0).<br>Software-controlled to bypass the LSE oscillator (in debug mode). |
| 1 | `LSERDY` | r | LSE oscillator ready.<br>`0`: Not ready<br>`1`: Ready After the LSEON bit is cleared, LSERDY goes low after 6 external low-speed oscillator clock cycles.<br>Set and cleared by hardware to indicate when the external 32 kHz oscillator is ready (stable): |
| 0 | `LSEON` | rw | LSE oscillator enable.<br>`0`: Disable<br>`1`: Enable<br>Software-controlled to enable LSE oscillator: |

### RCC_CSR2

Offset: `0x60`. Reset: `0xXX00 0000`. [RM0490 ch 6.4.23](../../stm32c0-ref-manual.pdf#page=161).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `LPWRRSTF` | r | Low-power reset flag.<br>`0`: No illegal mode reset occurred<br>`1`: Illegal mode reset occurred This operates only if nRST_STOP, or nRST_STDBY or nRST_SHDW option bits are cleared.<br>Set by hardware when a reset occurs due to illegal Stop, or Standby, or Shutdown mode entry. |
| 30 | `WWDGRSTF` | r | Window watchdog reset flag.<br>`0`: No window watchdog reset occurred<br>`1`: Window watchdog reset occurred<br>Set by hardware when a window watchdog reset occurs. |
| 29 | `IWDGRSTF` | r | Independent window watchdog reset flag.<br>`0`: No independent watchdog reset occurred<br>`1`: Independent watchdog reset occurred<br>Set by hardware when an independent watchdog reset domain occurs. |
| 28 | `SFTRSTF` | r | Software reset flag.<br>`0`: No software reset occurred<br>`1`: Software reset occurred<br>Set by hardware when a software reset occurs. |
| 27 | `PWRRSTF` | r | BOR or POR/PDR flag.<br>`0`: No BOR or POR occurred<br>`1`: BOR or POR occurred<br>Set by hardware when a BOR or POR/PDR occurs. |
| 26 | `PINRSTF` | r | Pin or other system reset flag.<br>`0`: No system reset occurred<br>`1`: System reset occurred<br>Set by hardware when a system reset from PF2-NRST pin or from any other source occurs. |
| 25 | `OBLRSTF` | r | Option byte loader reset flag.<br>`0`: No reset from Option byte loading occurred<br>`1`: Reset from Option byte loading occurred<br>Set by hardware when a reset from the Option byte loading occurs. |
| 24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | `RMVF` | rw | Remove reset flags.<br>`0`: No effect<br>`1`: Clear reset flags<br>Set by software to clear the reset flags. |
| 22:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `LSIRDY` | r | LSI oscillator ready.<br>`0`: Not ready<br>`1`: Ready After the LSION bit is cleared, LSIRDY goes low after 3 LSI oscillator clock cycles. This bit can be set even if LSION = 0 if the LSI is requested by the Clock Security System on LSE, by the Independent Watchdog or by the RTC.<br>Set and cleared by hardware to indicate when the LSI oscillator is ready (stable): |
| 0 | `LSION` | rw | LSI oscillator enable.<br>`0`: Disable<br>`1`: Enable<br>Software-controlled to enable/disable the LSI oscillator: |

[Reference index](../README.md)
