# ADC — register reference

Base: `0x40012400`. C011 has one ADC; external channels depend on the package.
Startup follows clock selection → regulator stabilization → calibration → enable and
ready → sampling/sequence setup → conversion. Follow ch 16 startup delays and state
restrictions; the tables are field lookups, not a complete initialization sequence.
Internal temperature/reference inputs also need enable and settling time; see
[factory calibration](signature.md).

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [ADC_ISR](#adc_isr) | Read and acknowledge conversion, watchdog and readiness flags. | ch 16.12.1 |
| [ADC_IER](#adc_ier) | Enable ADC interrupts. | ch 16.12.2 |
| [ADC_CR](#adc_cr) | Enable the regulator, calibrate, enable or stop the ADC. | ch 16.12.3 |
| [ADC_CFGR1](#adc_cfgr1) | Configure conversion modes, triggers, alignment and DMA. | ch 16.12.4 |
| [ADC_CFGR2](#adc_cfgr2) | Select the ADC clock and oversampling settings. | ch 16.12.5 |
| [ADC_SMPR](#adc_smpr) | Choose sampling times for individual channels. | ch 16.12.6 |
| [ADC_AWD1TR](#adc_awd1tr) | Set analog watchdog 1 low/high thresholds. | ch 16.12.7 |
| [ADC_AWD2TR](#adc_awd2tr) | Set analog watchdog 2 low/high thresholds. | ch 16.12.8 |
| [ADC_CHSELR — CHSELRMOD = 0](#adc_chselr--chselrmod--0) | Select a channel bitmap for ascending/descending scanning. | ch 16.12.9 |
| [ADC_CHSELR — CHSELRMOD = 1](#adc_chselr--chselrmod--1) | Program an explicit conversion sequence of up to eight entries. | ch 16.12.10 |
| [ADC_AWD3TR](#adc_awd3tr) | Set analog watchdog 3 low/high thresholds. | ch 16.12.11 |
| [ADC_DR](#adc_dr) | Read the latest conversion result. | ch 16.12.12 |
| [ADC_AWD2CR](#adc_awd2cr) | Select channels monitored by analog watchdog 2. | ch 16.12.13 |
| [ADC_AWD3CR](#adc_awd3cr) | Select channels monitored by analog watchdog 3. | ch 16.12.14 |
| [ADC_CALFACT](#adc_calfact) | Read or set the ADC calibration factor. | ch 16.12.15 |
| [ADC_CCR](#adc_ccr) | Set the common prescaler and enable internal analog inputs. | ch 16.12.16 |

## Registers

### ADC_ISR

Offset: `0x00`. Reset: `0x0000 0000`. [RM0490 ch 16.12.1](../../stm32c0-ref-manual.pdf#page=326).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | `CCRDY` | rc_w1 | Channel-configuration ready: 0 means the new CHSELR/CHSELRMOD/SCANDIR setting is not applied; 1 means it is applied. Write 1 to acknowledge. Wait for this flag before another configuration change or ADSTART; clear it before a new reconfiguration. |
| 12 | Reserved | — | Reserved; preserve the reset value. |
| 11 | `EOCAL` | rc_w1 | End Of Calibration flag.<br>`0`: Calibration is not complete<br>`1`: Calibration is complete<br>Set by hardware when calibration is complete. It is cleared by software writing 1 to it. |
| 10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `AWD3` | rc_w1 | Analog watchdog 3 flag.<br>`0`: No analog watchdog event occurred (or the flag event was already acknowledged and cleared by software)<br>`1`: Analog watchdog event occurred<br>Set by hardware when the converted voltage crosses the values programmed in ADC_AWD3TR and ADC_AWD3TR registers. It is cleared by software by programming it to 1. |
| 8 | `AWD2` | rc_w1 | Analog watchdog 2 flag.<br>`0`: No analog watchdog event occurred (or the flag event was already acknowledged and cleared by software)<br>`1`: Analog watchdog event occurred<br>Set by hardware when the converted voltage crosses the values programmed in ADC_AWD2TR and ADC_AWD2TR registers. It is cleared by software programming it it. |
| 7 | `AWD1` | rc_w1 | Analog watchdog 1 flag.<br>`0`: No analog watchdog event occurred (or the flag event was already acknowledged and cleared by software)<br>`1`: Analog watchdog event occurred<br>Set by hardware when the converted voltage crosses the values programmed in ADC_TR1 and ADC_HR1 registers. It is cleared by software by programming it to 1. |
| 6:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `OVR` | rc_w1 | ADC overrun.<br>`0`: No overrun occurred (or the flag event was already acknowledged and cleared by software)<br>`1`: Overrun has occurred<br>Set by hardware when an overrun occurs, meaning that a new conversion has complete while the EOC flag was already set. It is cleared by software writing 1 to it. |
| 3 | `EOS` | rc_w1 | End of sequence flag.<br>`0`: Conversion sequence not complete (or the flag event was already acknowledged and cleared by software)<br>`1`: Conversion sequence complete<br>Set by hardware at the end of the conversion of a sequence of channels selected by the CHSEL bits. It is cleared by software writing 1 to it. |
| 2 | `EOC` | rc_w1 | End of conversion flag.<br>`0`: Channel conversion not complete (or the flag event was already acknowledged and cleared by software)<br>`1`: Channel conversion complete<br>Set by hardware at the end of each conversion of a channel when a new data result is available in the ADC_DR register. It is cleared by software writing 1 to it or by reading the ADC_DR register. |
| 1 | `EOSMP` | rc_w1 | End of sampling flag.<br>`0`: Not at the end of the sampling phase (or the flag event was already acknowledged and cleared by software)<br>`1`: End of sampling phase reached<br>Set by hardware during the conversion, at the end of the sampling phase.It is cleared by software by programming it to '1'. |
| 0 | `ADRDY` | rc_w1 | ADC ready.<br>`0`: ADC not yet ready to start conversion (or the flag event was already acknowledged and cleared by software)<br>`1`: ADC is ready to start conversion<br>Set by hardware after the ADC has been enabled (ADEN = 1) and when the ADC reaches a state where it is ready to accept conversion requests. It is cleared by software writing 1 to it. |

### ADC_IER

Offset: `0x04`. Reset: `0x0000 0000`. [RM0490 ch 16.12.2](../../stm32c0-ref-manual.pdf#page=327).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | `CCRDYIE` | rw | Channel Configuration Ready Interrupt enable.<br>`0`: Channel configuration ready interrupt disabled<br>`1`: Channel configuration ready interrupt enabled<br>Software-controlled to enable/disable the channel configuration ready interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 12 | Reserved | — | Reserved; preserve the reset value. |
| 11 | `EOCALIE` | rw | End of calibration interrupt enable.<br>`0`: End of calibration interrupt disabled<br>`1`: End of calibration interrupt enabled<br>Software-controlled to enable/disable the end of calibration interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `AWD3IE` | rw | Analog watchdog 3 interrupt enable.<br>`0`: Analog watchdog interrupt disabled<br>`1`: Analog watchdog interrupt enabled<br>Software-controlled to enable/disable the analog watchdog interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 8 | `AWD2IE` | rw | Analog watchdog 2 interrupt enable.<br>`0`: Analog watchdog interrupt disabled<br>`1`: Analog watchdog interrupt enabled<br>Software-controlled to enable/disable the analog watchdog interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 7 | `AWD1IE` | rw | Analog watchdog 1 interrupt enable.<br>`0`: Analog watchdog interrupt disabled<br>`1`: Analog watchdog interrupt enabled<br>Software-controlled to enable/disable the analog watchdog interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 6:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `OVRIE` | rw | Overrun interrupt enable.<br>`0`: Overrun interrupt disabled<br>`1`: Overrun interrupt enabled. An interrupt is generated when the OVR bit is set.<br>Software-controlled to enable/disable the overrun interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 3 | `EOSIE` | rw | End of conversion sequence interrupt enable.<br>`0`: EOS interrupt disabled<br>`1`: EOS interrupt enabled. An interrupt is generated when the EOS bit is set.<br>Software-controlled to enable/disable the end of sequence of conversions interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 2 | `EOCIE` | rw | End of conversion interrupt enable.<br>`0`: EOC interrupt disabled<br>`1`: EOC interrupt enabled. An interrupt is generated when the EOC bit is set.<br>Software-controlled to enable/disable the end of conversion interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 1 | `EOSMPIE` | rw | End of sampling flag interrupt enable.<br>`0`: EOSMP interrupt disabled.<br>`1`: EOSMP interrupt enabled. An interrupt is generated when the EOSMP bit is set.<br>Software-controlled to enable/disable the end of the sampling phase interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |
| 0 | `ADRDYIE` | rw | ADC ready interrupt enable.<br>`0`: ADRDY interrupt disabled.<br>`1`: ADRDY interrupt enabled. An interrupt is generated when the ADRDY bit is set.<br>Software-controlled to enable/disable the ADC Ready interrupt. Write only when ADSTART bit is cleared (this ensures that no conversion is ongoing). |

### ADC_CR

Offset: `0x08`. Reset: `0x0000 0000`. [RM0490 ch 16.12.3](../../stm32c0-ref-manual.pdf#page=329).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `ADCAL` | rs | ADC calibration.<br>`0`: Calibration complete<br>`1`: Write 1 to calibrate the ADC. Read at 1 means that a calibration is in progress.<br>Set by software to start the calibration of the ADC. It is cleared by hardware after calibration is complete. The software is allowed to set ADCAL only when the ADC is disabled (ADCAL = 0, ADSTART = 0, ADSTP = 0, ADDIS = 0, AUTOFF = 0, and ADEN = 0). The software is allowed to update the calibration factor by writing ADC_CALFACT only when ADEN = 1 and ADSTART = 0 (ADC enabled and no conversion is ongoing). |
| 30:29 | Reserved | — | Reserved; preserve the reset value. |
| 28 | `ADVREGEN` | rw | ADC Voltage Regulator Enable.<br>`0`: ADC voltage regulator disabled<br>`1`: ADC voltage regulator enabled<br>Set by software, to enable the ADC internal voltage regulator. It is cleared by software to disable the voltage regulator. It can be cleared only if ADEN is cleared. The software is allowed to program this bit field only when the ADC is disabled (ADCAL = 0, ADSTART = 0, ADSTP = 0, ADDIS = 0 and ADEN = 0). |
| 27:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `ADSTP` | rs | ADC stop conversion command.<br>`0`: No ADC stop conversion command ongoing<br>`1`: Write 1 to stop the ADC. Read 1 means that an ADSTP command is in progress.<br>Set by software to stop and discard an ongoing conversion (ADSTP Command). It is cleared by hardware when the conversion is effectively discarded and the ADC is ready to accept a new start conversion command. Setting ADSTP to '1' is only effective when ADSTART = 1 and ADDIS = 0 (ADC is enabled and may be converting and there is no pending request to disable the ADC) |
| 3 | Reserved | — | Reserved; preserve the reset value. |
| 2 | `ADSTART` | rs | Write 1 to start a software-triggered conversion or arm hardware triggering through EXTEN. Requires ADEN = 1, ADDIS = 0 and channel configuration ready. Reads 1 while armed/running. With software triggers, hardware clears it at EOS in single-sequence mode or EOC in discontinuous mode; otherwise ADSTP clears it when stopping completes. |
| 1 | `ADDIS` | rs | ADC disable command.<br>`0`: No ADDIS command ongoing<br>`1`: Write 1 to disable the ADC. Read 1 means that an ADDIS command is in progress.<br>Set by software to disable the ADC (ADDIS command) and put it into power-down state (OFF state). It is cleared by hardware once the ADC is effectively disabled (ADEN is also cleared by hardware at this time). Setting ADDIS to '1' is only effective when ADEN = 1 and ADSTART = 0 (which ensures that no conversion is ongoing) |
| 0 | `ADEN` | rs | ADC enable command.<br>`0`: ADC is disabled (OFF state)<br>`1`: Write 1 to enable the ADC.<br>Set by software to enable the ADC. The ADC is effectively ready to operate once the ADRDY flag has been set. It is cleared by hardware when the ADC is disabled, after the execution of the ADDIS command. The software is allowed to set ADEN only when ADCAL = 0, ADSTP = 0, ADSTART = 0, ADDIS = 0, ADEN = 0, and ADVREGEN = 1. |

### ADC_CFGR1

Offset: `0x0C`. Reset: `0x0000 0000`. [RM0490 ch 16.12.4](../../stm32c0-ref-manual.pdf#page=331).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | Reserved | — | Reserved; preserve the reset value. |
| 30:26 | `AWD1CH` | rw | Channel monitored by analog watchdog 1 in single-channel mode. Values 0–16 select the matching C011 ADC channel; 17–31 are unavailable/reserved on C011. Also select that channel in CHSELR. |
| 25:24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | `AWD1EN` | rw | Analog watchdog enable.<br>`0`: Analog watchdog 1 disabled<br>`1`: Analog watchdog 1 enabled |
| 22 | `AWD1SGL` | rw | Enable the watchdog on a single channel or on all channels.<br>`0`: Analog watchdog 1 enabled on all channels<br>`1`: Analog watchdog 1 enabled on a single channel<br>Software-controlled to enable the analog watchdog on the channel identified by the AWDCH[4:0] bits or on all the channels |
| 21 | `CHSELRMOD` | rw | Mode selection of the ADC_CHSELR register.<br>`0`: Each bit of the ADC_CHSELR register enables an input<br>`1`: ADC_CHSELR register is able to sequence up to 8 channels<br>Software-controlled to control the ADC_CHSELR feature: If CCRDY is not yet asserted after channel configuration (writing ADC_CHSELR register or changing CHSELRMOD or SCANDIR), the value written to this bit is ignored. |
| 20:17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | `DISCEN` | rw | Discontinuous mode.<br>`0`: Discontinuous mode disabled<br>`1`: Discontinuous mode enabled<br>Software-controlled to enable/disable discontinuous mode. It is not possible to have both discontinuous mode and continuous mode enabled: it is forbidden to set both bits DISCEN = 1 and CONT = 1. |
| 15 | `AUTOFF` | rw | Auto-off mode.<br>`0`: Auto-off mode disabled<br>`1`: Auto-off mode enabled<br>Software-controlled to enable/disable auto-off mode. |
| 14 | `WAIT` | rw | Wait conversion mode.<br>`0`: Wait conversion mode off<br>`1`: Wait conversion mode on<br>Software-controlled to enable/disable wait conversion mode. |
| 13 | `CONT` | rw | Single / continuous conversion mode.<br>`0`: Single conversion mode<br>`1`: Continuous conversion mode<br>If it is set, conversion takes place continuously until it is cleared. It is not possible to have both discontinuous mode and continuous mode enabled: it is forbidden to set both bits DISCEN = 1 and CONT = 1. |
| 12 | `OVRMOD` | rw | Overrun management mode.<br>`0`: ADC_DR register is preserved with the old data when an overrun is detected.<br>`1`: ADC_DR register is overwritten with the last conversion result when an overrun is detected.<br>Software-controlled and configure the way data overruns are managed. |
| 11:10 | `EXTEN` | rw | External trigger enable and polarity selection.<br>`00`: Hardware trigger detection disabled (conversions can be started by software)<br>`01`: Hardware trigger detection on the rising edge<br>`10`: Hardware trigger detection on the falling edge<br>`11`: Hardware trigger detection on both the rising and falling edges<br>Software-controlled to select the external trigger polarity and enable the trigger. |
| 9 | Reserved | — | Reserved; preserve the reset value. |
| 8:6 | `EXTSEL` | rw | External trigger: `000` TIM1_TRGO2; `001` TIM1_CC4; `011` TIM3_TRGO; `111` EXTI11. `010` and `100` select absent TIM2/TIM15 routes; `101`/`110` are reserved. Change with the ADC disabled; EXTEN selects the trigger edge (ch 16.4.1, Table 69). |
| 5 | `ALIGN` | rw | Data alignment.<br>`0`: Right alignment<br>`1`: Left alignment<br>Software-controlled to select right or left alignment. |
| 4:3 | `RES` | rw | Data resolution.<br>`00`: 12 bits<br>`01`: 10 bits<br>`10`: 8 bits<br>`11`: 6 bits<br>Written by software to select the resolution of the conversion. |
| 2 | `SCANDIR` | rw | Scan sequence direction.<br>`0`: Upward scan (from CHSEL0 to CHSEL22)<br>`1`: Backward scan (from CHSEL22 to CHSEL0)<br>Software-controlled to select the direction in which the channels is scanned in the sequence. It is effective only if CHSELMOD bit is cleared. If CCRDY is not yet asserted after channel configuration (writing ADC_CHSELR register or changing CHSELRMOD or SCANDIR), the value written to this bit is ignored. |
| 1 | `DMACFG` | rw | Direct memory access configuration.<br>`0`: DMA one shot mode selected<br>`1`: DMA circular mode selected For more details, refer to ch 16.6.5: Managing converted data using the DMA on page 311.<br>Software-controlled to select between two DMA modes of operation and is effective only when DMAEN = 1. |
| 0 | `DMAEN` | rw | Direct memory access enable.<br>`0`: DMA disabled<br>`1`: DMA enabled<br>Software-controlled to enable the generation of DMA requests. For more details, refer to ch 16.6.5: Managing converted data using the DMA on page 311. |

### ADC_CFGR2

Offset: `0x10`. Reset: `0x0000 0000`. [RM0490 ch 16.12.5](../../stm32c0-ref-manual.pdf#page=334).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `CKMODE` | rw | ADC clock mode.<br>`00`: ADCCLK (Asynchronous clock mode), generated at product level (refer to RCC section)<br>`01`: PCLK/2 (Synchronous clock mode)<br>`10`: PCLK/4 (Synchronous clock mode)<br>`11`: PCLK (Synchronous clock mode). This configuration must be enabled only if PCLK has a 50% duty clock cycle (APB prescaler configured inside the RCC must be bypassed and the system clock must by 50% duty cycle) In all synchronous clock modes, there is no jitter in the delay from a timer trigger to the start of a conversion.<br>Software-controlled to define how the analog ADC is clocked: Write only when the ADC is disabled (ADCAL = 0, ADSTART = 0, ADSTP = 0, ADDIS = 0 and ADEN = 0). |
| 29 | `LFTRIG` | rw | Low frequency trigger mode enable.<br>`0`: Low Frequency Trigger Mode disabled<br>`1`: Low Frequency Trigger Mode enabled<br>Write only when ADEN bit is cleared. |
| 28:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `TOVS` | rw | Triggered Oversampling.<br>`0`: All oversampled conversions for a channel are done consecutively after a trigger<br>`1`: Each oversampled conversion for a channel needs a trigger<br>Write only when ADEN bit is cleared. |
| 8:5 | `OVSS` | rw | Oversampling shift.<br>`0000`: No shift<br>`0001`: Shift 1-bit<br>`0010`: Shift 2-bits<br>`0011`: Shift 3-bits<br>`0100`: Shift 4-bits<br>`0101`: Shift 5-bits<br>`0110`: Shift 6-bits<br>`0111`: Shift 7-bits<br>`1000`: Shift 8-bits<br>`Others`: Reserved<br>Write only when ADEN bit is cleared. |
| 4:2 | `OVSR` | rw | Oversampling ratio.<br>`000`: 2x<br>`001`: 4x<br>`010`: 8x<br>`011`: 16x<br>`100`: 32x<br>`101`: 64x<br>`110`: 128x<br>`111`: 256x Starting from 32x, it is mandatory to use OVSS[3:0] to reduce the data size to less than 16 bits to fit to the ADC_DR register. For example, if OVSR[2:0] is configured to 32x, the data width is 17 bits, and OVSS[3:0] must be set to 1-bit shift.<br>This bit filed defines the number of oversampling ratio. Write only when ADEN bit is cleared. |
| 1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `OVSE` | rw | Oversampler Enable.<br>`0`: Oversampler disabled<br>`1`: Oversampler enabled<br>Write only when ADEN bit is cleared. |

### ADC_SMPR

Offset: `0x14`. Reset: `0x0000 0000`. [RM0490 ch 16.12.6](../../stm32c0-ref-manual.pdf#page=336).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | Reserved | — | Reserved; preserve the reset value. |
| 30:25 | Reserved | — | Reserved on C011; ADC channels 17–22 belong to larger C0 variants. |
| 24 | `SMPSEL16` | rw | Channel 16. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 23 | `SMPSEL15` | rw | Channel 15. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 22 | `SMPSEL14` | rw | Channel 14. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 21 | `SMPSEL13` | rw | Channel 13. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 20 | `SMPSEL12` | rw | Channel 12. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 19 | `SMPSEL11` | rw | Channel 11. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 18 | `SMPSEL10` | rw | Channel 10. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 17 | `SMPSEL9` | rw | Channel 9. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 16 | `SMPSEL8` | rw | Channel 8. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 15 | `SMPSEL7` | rw | Channel 7. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 14 | `SMPSEL6` | rw | Channel 6. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 13 | `SMPSEL5` | rw | Channel 5. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 12 | `SMPSEL4` | rw | Channel 4. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 11 | `SMPSEL3` | rw | Channel 3. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 10 | `SMPSEL2` | rw | Channel 2. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 9 | `SMPSEL1` | rw | Channel 1. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 8 | `SMPSEL0` | rw | Channel 0. Sampling-time selector: `0` uses SMP1; `1` uses SMP2. Change only while ADSTART = 0. |
| 7 | Reserved | — | Reserved; preserve the reset value. |
| 6:4 | `SMP2` | rw | Sampling time selection 2.<br>`000`: 1.5 ADC clock cycles<br>`001`: 3.5 ADC clock cycles<br>`010`: 7.5 ADC clock cycles<br>`011`: 12.5 ADC clock cycles<br>`100`: 19.5 ADC clock cycles<br>`101`: 39.5 ADC clock cycles<br>`110`: 79.5 ADC clock cycles<br>`111`: 160.5 ADC clock cycles<br>Written by software to select the sampling time that applies to all channels. Write only when ADSTART = 0 (which ensures that no conversion is ongoing). |
| 3 | Reserved | — | Reserved; preserve the reset value. |
| 2:0 | `SMP1` | rw | Sampling time selection 1.<br>`000`: 1.5 ADC clock cycles<br>`001`: 3.5 ADC clock cycles<br>`010`: 7.5 ADC clock cycles<br>`011`: 12.5 ADC clock cycles<br>`100`: 19.5 ADC clock cycles<br>`101`: 39.5 ADC clock cycles<br>`110`: 79.5 ADC clock cycles<br>`111`: 160.5 ADC clock cycles<br>Written by software to select the sampling time that applies to all channels. Write only when ADSTART = 0 (which ensures that no conversion is ongoing). |

 Channels 9/10 are temperature/VREFINT, 15/16 are VDDA/VSSA. External channels 0–8 and 11–14 require available package pins (ch 16.4.6).

### ADC_AWD1TR

Offset: `0x20`. Reset: `0x0FFF 0000`. [RM0490 ch 16.12.7](../../stm32c0-ref-manual.pdf#page=337).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | Reserved | — | Reserved; preserve the reset value. |
| 27:16 | `HT1` | rw | Analog watchdog 1 higher threshold.<br>Written by software to define the higher threshold for the analog watchdog. |
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11:0 | `LT1` | rw | Analog watchdog 1 lower threshold.<br>Written by software to define the lower threshold for the analog watchdog. |

### ADC_AWD2TR

Offset: `0x24`. Reset: `0x0FFF 0000`. [RM0490 ch 16.12.8](../../stm32c0-ref-manual.pdf#page=337).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | Reserved | — | Reserved; preserve the reset value. |
| 27:16 | `HT2` | rw | Analog watchdog 2 higher threshold.<br>Written by software to define the higher threshold for the analog watchdog. |
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11:0 | `LT2` | rw | Analog watchdog 2 lower threshold.<br>Written by software to define the lower threshold for the analog watchdog. |

### ADC_CHSELR — CHSELRMOD = 0

Offset: `0x28`. Reset: `0x0000 0000`. [RM0490 ch 16.12.9](../../stm32c0-ref-manual.pdf#page=337).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:23 | Reserved | — | Reserved; preserve the reset value. |
| 22:17 | Reserved | — | Reserved on C011; ADC channels 17–22 belong to larger C0 variants. |
| 16 | `CHSEL16` | rw | Channel 16. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 15 | `CHSEL15` | rw | Channel 15. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 14 | `CHSEL14` | rw | Channel 14. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 13 | `CHSEL13` | rw | Channel 13. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 12 | `CHSEL12` | rw | Channel 12. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 11 | `CHSEL11` | rw | Channel 11. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 10 | `CHSEL10` | rw | Channel 10. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 9 | `CHSEL9` | rw | Channel 9. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 8 | `CHSEL8` | rw | Channel 8. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 7 | `CHSEL7` | rw | Channel 7. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 6 | `CHSEL6` | rw | Channel 6. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 5 | `CHSEL5` | rw | Channel 5. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 4 | `CHSEL4` | rw | Channel 4. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 3 | `CHSEL3` | rw | Channel 3. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 2 | `CHSEL2` | rw | Channel 2. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 1 | `CHSEL1` | rw | Channel 1. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |
| 0 | `CHSEL0` | rw | Channel 0. Channel selection: `0` skip; `1` include in the bitmap sequence. SCANDIR selects ascending/descending order. Change only while ADSTART = 0; wait for CCRDY. |

 Channels 9/10 are temperature/VREFINT, 15/16 are VDDA/VSSA. External channels 0–8 and 11–14 require available package pins (ch 16.4.6).

### ADC_CHSELR — CHSELRMOD = 1

Offset: `0x28`. Reset: `0x0000 0000`. [RM0490 ch 16.12.10](../../stm32c0-ref-manual.pdf#page=338).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | `SQ8` | rw | Sequence position 8: values 0–14 select channels 0–14; `1111` ends the sequence. Positions after the first end marker are ignored. Change only with ADSTART = 0, then wait for CCRDY before conversion. This layout cannot select channels 15/16. |
| 27:24 | `SQ7` | rw | Sequence position 7: values 0–14 select channels 0–14; `1111` ends the sequence. Positions after the first end marker are ignored. Change only with ADSTART = 0, then wait for CCRDY before conversion. This layout cannot select channels 15/16. |
| 23:20 | `SQ6` | rw | Sequence position 6: values 0–14 select channels 0–14; `1111` ends the sequence. Positions after the first end marker are ignored. Change only with ADSTART = 0, then wait for CCRDY before conversion. This layout cannot select channels 15/16. |
| 19:16 | `SQ5` | rw | Sequence position 5: values 0–14 select channels 0–14; `1111` ends the sequence. Positions after the first end marker are ignored. Change only with ADSTART = 0, then wait for CCRDY before conversion. This layout cannot select channels 15/16. |
| 15:12 | `SQ4` | rw | Sequence position 4: values 0–14 select channels 0–14; `1111` ends the sequence. Positions after the first end marker are ignored. Change only with ADSTART = 0, then wait for CCRDY before conversion. This layout cannot select channels 15/16. |
| 11:8 | `SQ3` | rw | Sequence position 3: values 0–14 select channels 0–14; `1111` ends the sequence. Positions after the first end marker are ignored. Change only with ADSTART = 0, then wait for CCRDY before conversion. This layout cannot select channels 15/16. |
| 7:4 | `SQ2` | rw | Sequence position 2: values 0–14 select channels 0–14; `1111` ends the sequence. Positions after the first end marker are ignored. Change only with ADSTART = 0, then wait for CCRDY before conversion. This layout cannot select channels 15/16. |
| 3:0 | `SQ1` | rw | Sequence position 1: values 0–14 select channels 0–14; `1111` ends the sequence. Positions after the first end marker are ignored. Change only with ADSTART = 0, then wait for CCRDY before conversion. This layout cannot select channels 15/16. |

### ADC_AWD3TR

Offset: `0x2C`. Reset: `0x0FFF 0000`. [RM0490 ch 16.12.11](../../stm32c0-ref-manual.pdf#page=340).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | Reserved | — | Reserved; preserve the reset value. |
| 27:16 | `HT3` | rw | Analog watchdog 3 higher threshold.<br>Written by software to define the higher threshold for the analog watchdog. |
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11:0 | `LT3` | rw | Analog watchdog 3lower threshold.<br>Written by software to define the lower threshold for the analog watchdog. |

### ADC_DR

Offset: `0x40`. Reset: `0x0000 0000`. [RM0490 ch 16.12.12](../../stm32c0-ref-manual.pdf#page=341).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `DATA` | r | Converted data.<br>Read-only. Just after a calibration is complete, DATA[6:0] contains the calibration factor. |

### ADC_AWD2CR

Offset: `0xA0`. Reset: `0x0000 0000`. [RM0490 ch 16.12.13](../../stm32c0-ref-manual.pdf#page=341).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:23 | Reserved | — | Reserved; preserve the reset value. |
| 22:17 | Reserved | — | Reserved on C011; ADC channels 17–22 belong to larger C0 variants. |
| 16 | `AWD2CH16` | rw | Channel 16. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 15 | `AWD2CH15` | rw | Channel 15. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 14 | `AWD2CH14` | rw | Channel 14. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 13 | `AWD2CH13` | rw | Channel 13. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 12 | `AWD2CH12` | rw | Channel 12. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 11 | `AWD2CH11` | rw | Channel 11. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 10 | `AWD2CH10` | rw | Channel 10. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 9 | `AWD2CH9` | rw | Channel 9. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 8 | `AWD2CH8` | rw | Channel 8. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 7 | `AWD2CH7` | rw | Channel 7. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 6 | `AWD2CH6` | rw | Channel 6. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 5 | `AWD2CH5` | rw | Channel 5. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 4 | `AWD2CH4` | rw | Channel 4. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 3 | `AWD2CH3` | rw | Channel 3. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 2 | `AWD2CH2` | rw | Channel 2. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 1 | `AWD2CH1` | rw | Channel 1. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |
| 0 | `AWD2CH0` | rw | Channel 0. Analog watchdog 2 selection: `0` do not monitor this channel; `1` monitor it. |

 Channels 9/10 are temperature/VREFINT, 15/16 are VDDA/VSSA. External channels 0–8 and 11–14 require available package pins (ch 16.4.6).

### ADC_AWD3CR

Offset: `0xA4`. Reset: `0x0000 0000`. [RM0490 ch 16.12.14](../../stm32c0-ref-manual.pdf#page=342).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:23 | Reserved | — | Reserved; preserve the reset value. |
| 22:17 | Reserved | — | Reserved on C011; ADC channels 17–22 belong to larger C0 variants. |
| 16 | `AWD3CH16` | rw | Channel 16. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 15 | `AWD3CH15` | rw | Channel 15. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 14 | `AWD3CH14` | rw | Channel 14. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 13 | `AWD3CH13` | rw | Channel 13. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 12 | `AWD3CH12` | rw | Channel 12. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 11 | `AWD3CH11` | rw | Channel 11. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 10 | `AWD3CH10` | rw | Channel 10. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 9 | `AWD3CH9` | rw | Channel 9. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 8 | `AWD3CH8` | rw | Channel 8. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 7 | `AWD3CH7` | rw | Channel 7. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 6 | `AWD3CH6` | rw | Channel 6. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 5 | `AWD3CH5` | rw | Channel 5. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 4 | `AWD3CH4` | rw | Channel 4. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 3 | `AWD3CH3` | rw | Channel 3. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 2 | `AWD3CH2` | rw | Channel 2. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 1 | `AWD3CH1` | rw | Channel 1. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |
| 0 | `AWD3CH0` | rw | Channel 0. Analog watchdog 3 selection: `0` do not monitor this channel; `1` monitor it. |

 Channels 9/10 are temperature/VREFINT, 15/16 are VDDA/VSSA. External channels 0–8 and 11–14 require available package pins (ch 16.4.6).

### ADC_CALFACT

Offset: `0xB4`. Reset: `0x0000 0000`. [RM0490 ch 16.12.15](../../stm32c0-ref-manual.pdf#page=342).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:7 | Reserved | — | Reserved; preserve the reset value. |
| 6:0 | `CALFACT` | rw | Calibration factor.<br>Written by hardware or by software. – Software can write these bits with a new calibration factor. – Just after a calibration is complete, DATA[6:0] contains the calibration factor. Software can write these bits only when ADEN=1 (ADC is enabled and no calibration is ongoing and no conversion is ongoing). |

### ADC_CCR

Offset: `0x308`. Reset: `0x0000 0000`. [RM0490 ch 16.12.16](../../stm32c0-ref-manual.pdf#page=343).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | `TSEN` | rw | Temperature sensor buffer enable.<br>`0`: Temperature sensor buffer disabled<br>`1`: Temperature sensor buffer enabled<br>Software-controlled to enable/disable the temperature sensor buffer. Write only when ADSTART = 0 (which ensures that no conversion is ongoing). This bit must be cleared before entering low-power modes to avoid unwanted power consumption. |
| 22 | `VREFEN` | rw | VREFINT buffer enable.<br>`0`: VREFINT buffer disabled<br>`1`: VREFINT buffer enabled<br>Software-controlled to enable/disable the VREFINT buffer. Write only when ADSTART = 0 (which ensures that no conversion is ongoing). This bit must be cleared before entering low-power modes to avoid unwanted power consumption. |
| 21:18 | `PRESC` | rw | ADC prescaler.<br>`0000`: Input ADC clock not divided<br>`0001`: Input ADC clock divided by 2<br>`0010`: Input ADC clock divided by 4<br>`0011`: Input ADC clock divided by 6<br>`0100`: Input ADC clock divided by 8<br>`0101`: Input ADC clock divided by 10<br>`0110`: Input ADC clock divided by 12<br>`0111`: Input ADC clock divided by 16<br>`1000`: Input ADC clock divided by 32<br>`1001`: Input ADC clock divided by 64<br>`1010`: Input ADC clock divided by 128<br>`1011`: Input ADC clock divided by 256<br>`Other`: Reserved<br>Software-controlled to select the frequency of the clock to the ADC. Write only when the ADC is disabled (ADCAL = 0, ADSTART = 0, ADSTP = 0, ADDIS = 0 and ADEN = 0). |
| 17:0 | Reserved | — | Reserved; preserve the reset value. |

[Reference index](../README.md)
