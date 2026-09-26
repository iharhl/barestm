# TIM1 — register reference

Base: `0x40012C00`. Device timer capabilities are compared in DS13866 Table 7.

Use the register table below for CR1, interrupt/status/event controls, CNT, PSC, ARR and the timer's capture/compare registers. Read the preload/update rules before assuming a write changes an active counter immediately.

For a simple periodic timer, follow: clock source → prescaler/period → update event and flags → interrupt or output configuration → counter enable. This is a navigation checklist; the detailed chapter defines the exact sequence and constraints.

Compare supported modes and channels in the [device timer table](device.md#timers).

See [common timer field tables](timers.md) for CR1, prescaler, period, update and PWM settings.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [TIM1_CR1](#tim1_cr1) | Configure counting, update events, preload and clock division. | ch 17.4.1 |
| [TIM1_CR2](#tim1_cr2) | Configure trigger outputs and additional channel/output controls. | ch 17.4.2 |
| [TIM1_SMCR](#tim1_smcr) | Select slave mode, synchronization trigger and external clock filtering. | ch 17.4.3 |
| [TIM1_DIER](#tim1_dier) | Enable timer interrupt and supported DMA requests. | ch 17.4.4 |
| [TIM1_SR](#tim1_sr) | Read and acknowledge timer event flags. | ch 17.4.5 |
| [TIM1_EGR](#tim1_egr) | Generate update, capture/compare and other supported events in software. | ch 17.4.6 |
| [TIM1_CCMR1 — input capture](#tim1_ccmr1--input-capture) | Configure channel 1–2 capture inputs, filters and prescalers. | ch 17.4.7 |
| [TIM1_CCMR1 — output compare](#tim1_ccmr1--output-compare) | Configure channel 1–2 output-compare/PWM modes and preload. | ch 17.4.8 |
| [TIM1_CCMR2 — input capture](#tim1_ccmr2--input-capture) | Configure channel 3–4 capture inputs, filters and prescalers. | ch 17.4.9 |
| [TIM1_CCMR2 — output compare](#tim1_ccmr2--output-compare) | Configure channel 3–4 output-compare/PWM modes and preload. | ch 17.4.10 |
| [TIM1_CCER](#tim1_ccer) | Enable channels and select capture/output polarity. | ch 17.4.11 |
| [TIM1_CNT](#tim1_cnt) | Read or set the running counter. | ch 17.4.12 |
| [TIM1_PSC](#tim1_psc) | Set the counter clock prescaler. | ch 17.4.13 |
| [TIM1_ARR](#tim1_arr) | Set the counter period/auto-reload value. | ch 17.4.14 |
| [TIM1_RCR](#tim1_rcr) | Set how many counter cycles precede an update event. | ch 17.4.15 |
| [TIM1_CCR1](#tim1_ccr1) | Read the captured count or set the compare value for channel 1. | ch 17.4.16 |
| [TIM1_CCR2](#tim1_ccr2) | Read the captured count or set the compare value for channel 2. | ch 17.4.17 |
| [TIM1_CCR3](#tim1_ccr3) | Read the captured count or set the compare value for channel 3. | ch 17.4.18 |
| [TIM1_CCR4](#tim1_ccr4) | Read the captured count or set the compare value for channel 4. | ch 17.4.19 |
| [TIM1_BDTR](#tim1_bdtr) | Configure break protection, dead time and main output enable. | ch 17.4.20 |
| [TIM1_DCR](#tim1_dcr) | Select the register range for timer DMA bursts. | ch 17.4.21 |
| [TIM1_DMAR](#tim1_dmar) | Access timer registers through the DMA-burst interface. | ch 17.4.22 |
| [TIM1_CCMR3 — output compare](#tim1_ccmr3--output-compare) | Configure channel 5–6 output-compare/PWM modes and preload. | ch 17.4.23 |
| [TIM1_CCR5](#tim1_ccr5) | Read the captured count or set the compare value for channel 5. | ch 17.4.24 |
| [TIM1_CCR6](#tim1_ccr6) | Read the captured count or set the compare value for channel 6. | ch 17.4.25 |
| [TIM1_AF1](#tim1_af1) | Select alternate trigger or break-input routing. | ch 17.4.26 |
| [TIM1_AF2](#tim1_af2) | Configure additional break-input routing. | ch 17.4.27 |
| [TIM1_TISEL](#tim1_tisel) | Select the signal connected to each timer input. | ch 17.4.28 |

## Registers

### TIM1_CR1

Offset: `0x00`. Reset: `0x0000`. [RM0490 ch 17.4.1](../../stm32c0-ref-manual.pdf#page=407).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11 | `UIFREMAP` | rw | UIF status bit remapping.<br>`0`: No remapping. UIF status bit is not copied to TIMx_CNT register bit 31.<br>`1`: Remapping enabled. UIF status bit is copied to TIMx_CNT register bit 31. |
| 10 | Reserved | — | Reserved; preserve the reset value. |
| 9:8 | `CKD` | rw | Clock division.<br>`00`: TDTS=tCK_INT<br>`01`: TDTS=2*tCK_INT<br>`10`: TDTS=4*tCK_INT<br>`11`: Reserved, do not program this value<br>This bit-field indicates the division ratio between the timer clock (CK_INT) frequency and the dead-time and sampling clock (tDTS)used by the dead-time generators and the digital filters (ETR, TIx): TDTS = 1/fDTS, tCK_INT = 1/fCK_INT. |
| 7 | `ARPE` | rw | Auto-reload preload enable.<br>`0`: TIMx_ARR register is not buffered<br>`1`: TIMx_ARR register is buffered |
| 6:5 | `CMS` | rw | Center-aligned mode selection.<br>`00`: Edge-aligned mode. The counter counts up or down depending on the direction bit (DIR).<br>`01`: Center-aligned mode 1. The counter counts up and down alternatively. Output compare interrupt flags of channels configured in output (CCxS=00 in TIMx_CCMRx register) are set only when the counter is counting down.<br>`10`: Center-aligned mode 2. The counter counts up and down alternatively. Output compare interrupt flags of channels configured in output (CCxS=00 in TIMx_CCMRx register) are set only when the counter is counting up.<br>`11`: Center-aligned mode 3. The counter counts up and down alternatively. Output compare interrupt flags of channels configured in output (CCxS=00 in TIMx_CCMRx register) are set both when the counter is counting up or down.<br>Switch from edge-aligned mode to center-aligned mode as long as the counter is enabled (CEN=1) is not allowed |
| 4 | `DIR` | rw | Direction.<br>`0`: Counter used as upcounter<br>`1`: Counter used as downcounter<br>Read only when the timer is configured in Center-aligned mode or Encoder mode. |
| 3 | `OPM` | rw | One pulse mode.<br>`0`: Counter is not stopped at update event<br>`1`: Counter stops counting at the next update event (clearing the bit CEN) |
| 2 | `URS` | rw | Update request source.<br>`0`: Any of the following events generate an update interrupt or DMA request if enabled. These events can be:<br>`1`: Only counter overflow/underflow generates an update interrupt or DMA request if enabled.<br>Software-controlled to select the UEV event sources. |
| 1 | `UDIS` | rw | Update disable.<br>`0`: UEV enabled. The Update (UEV) event is generated by one of the following events:<br>`1`: UEV disabled. The Update event is not generated, shadow registers keep their value (ARR, PSC, CCRx). However the counter and the prescaler are reinitialized if the UG bit is set or if a hardware reset is received from the slave mode controller.<br>Software-controlled to enable/disable UEV event generation. |
| 0 | `CEN` | rw | Counter enable.<br>`0`: Counter disabled<br>`1`: Counter enabled<br>External clock, gated mode and encoder mode can work only if the CEN bit has been previously set by software. |

### TIM1_CR2

Offset: `0x04`. Reset: `0x0000 0000`. [RM0490 ch 17.4.2](../../stm32c0-ref-manual.pdf#page=408).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:20 | `MMS2` | rw | Master mode selection 2.<br>`0000`: Reset - the UG bit from the TIMx_EGR register is used as trigger output (TRGO2). If the reset is generated by the trigger input (slave mode controller configured in reset mode), the signal on TRGO2 is delayed compared to the actual reset.<br>`0001`: Enable - the Counter Enable signal CNT_EN is used as trigger output (TRGO2). It is useful to start several timers at the same time or to control a window in which a slave timer is enabled. The Counter Enable signal is generated by a logic AND between the CEN control bit and the trigger input when configured in Gated mode. When the Counter Enable signal is controlled by the trigger input, there is a delay on TRGO2, except if the Master/Slave mode is selected (see the MSM bit description in TIMx_SMCR register).<br>`0010`: Update - the update event is selected as trigger output (TRGO2). For instance, a master timer can then be used as a prescaler for a slave timer.<br>`0011`: Compare pulse - the trigger output sends a positive pulse when the CC1IF flag is to be set (even if it was already high), as soon as a capture or compare match occurs (TRGO2).<br>`0100`: Compare - OC1REFC signal is used as trigger output (TRGO2)<br>`0101`: Compare - OC2REFC signal is used as trigger output (TRGO2)<br>`0110`: Compare - OC3REFC signal is used as trigger output (TRGO2)<br>`0111`: Compare - OC4REFC signal is used as trigger output (TRGO2)<br>`1000`: Compare - OC5REFC signal is used as trigger output (TRGO2)<br>`1001`: Compare - OC6REFC signal is used as trigger output (TRGO2)<br>`1010`: Compare Pulse - OC4REFC rising or falling edges generate pulses on TRGO2<br>`1011`: Compare Pulse - OC6REFC rising or falling edges generate pulses on TRGO2<br>`1100`: Compare Pulse - OC4REFC or OC6REFC rising edges generate pulses on TRGO2<br>`1101`: Compare Pulse - OC4REFC rising or OC6REFC falling edges generate pulses on TRGO2<br>`1110`: Compare Pulse - OC5REFC or OC6REFC rising edges generate pulses on TRGO2<br>`1111`: Compare Pulse - OC5REFC rising or OC6REFC falling edges generate pulses on TRGO2<br>The information to be sent to ADC for synchronization (TRGO2) to be selected. The clock of the slave timer or ADC must be enabled prior to receive events from the master timer, and must not be changed on-the-fly while triggers are received from the master timer. |
| 19 | Reserved | — | Reserved; preserve the reset value. |
| 18 | `OIS6` | rw | Output Idle state 6 (OC6 output).<br>Refer to OIS1 bit |
| 17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | `OIS5` | rw | Output Idle state 5 (OC5 output).<br>Refer to OIS1 bit |
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14 | `OIS4` | rw | Output Idle state 4 (OC4 output).<br>Refer to OIS1 bit |
| 13 | `OIS3N` | rw | Output Idle state 3 (OC3N output).<br>Refer to OIS1N bit |
| 12 | `OIS3` | rw | Output Idle state 3 (OC3 output).<br>Refer to OIS1 bit |
| 11 | `OIS2N` | rw | Output Idle state 2 (OC2N output).<br>Refer to OIS1N bit |
| 10 | `OIS2` | rw | Output Idle state 2 (OC2 output).<br>Refer to OIS1 bit |
| 9 | `OIS1N` | rw | Output Idle state 1 (OC1N output).<br>`0`: OC1N=0 after a dead-time when MOE=0<br>`1`: OC1N=1 after a dead-time when MOE=0<br>This bit can not be modified as long as LOCK level 1, 2 or 3 has been programmed (LOCK bits in TIMx_BDTR register). |
| 8 | `OIS1` | rw | Output Idle state 1 (OC1 output).<br>`0`: OC1=0 (after a dead-time if OC1N is implemented) when MOE=0<br>`1`: OC1=1 (after a dead-time if OC1N is implemented) when MOE=0<br>This bit can not be modified as long as LOCK level 1, 2 or 3 has been programmed (LOCK bits in TIMx_BDTR register). |
| 7 | `TI1S` | rw | TI1 selection.<br>`0`: The TIMx_CH1 pin is connected to TI1 input<br>`1`: The TIMx_CH1, CH2 and CH3 pins are connected to the TI1 input (XOR combination) |
| 6:4 | `MMS` | rw | Master mode selection.<br>`000`: Reset - the UG bit from the TIMx_EGR register is used as trigger output (TRGO). If the reset is generated by the trigger input (slave mode controller configured in reset mode) then the signal on TRGO is delayed compared to the actual reset.<br>`001`: Enable - the Counter Enable signal CNT_EN is used as trigger output (TRGO). It is useful to start several timers at the same time or to control a window in which a slave timer is enable. The Counter Enable signal is generated by a logic AND between CEN control bit and the trigger input when configured in gated mode. When the Counter Enable signal is controlled by the trigger input, there is a delay on TRGO, except if the master/slave mode is selected (see the MSM bit description in TIMx_SMCR register).<br>`010`: Update - The update event is selected as trigger output (TRGO). For instance a master timer can then be used as a prescaler for a slave timer.<br>`011`: Compare Pulse - The trigger output send a positive pulse when the CC1IF flag is to be set (even if it was already high), as soon as a capture or a compare match occurred. (TRGO).<br>`100`: Compare - OC1REFC signal is used as trigger output (TRGO)<br>`101`: Compare - OC2REFC signal is used as trigger output (TRGO)<br>`110`: Compare - OC3REFC signal is used as trigger output (TRGO)<br>`111`: Compare - OC4REFC signal is used as trigger output (TRGO)<br>Selected information to be sent in master mode to slave timers for synchronization (TRGO). The clock of the slave timer or ADC must be enabled prior to receive events from the master timer, and must not be changed on-the-fly while triggers are received from the master timer. |
| 3 | `CCDS` | rw | Capture/compare DMA selection.<br>`0`: CCx DMA request sent when CCx event occurs<br>`1`: CCx DMA requests sent when update event occurs |
| 2 | `CCUS` | rw | Capture/compare control update selection.<br>`0`: When capture/compare control bits are preloaded (CCPC=1), they are updated by setting the COMG bit only<br>`1`: When capture/compare control bits are preloaded (CCPC=1), they are updated by setting the COMG bit or when an rising edge occurs on TRGI<br>This bit acts only on channels that have a complementary output. |
| 1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `CCPC` | rw | Capture/compare preloaded control.<br>`0`: CCxE, CCxNE and OCxM bits are not preloaded<br>`1`: CCxE, CCxNE and OCxM bits are preloaded, after having been written, they are updated only when a commutation event (COM) occurs (COMG bit set or rising edge detected on TRGI, depending on the CCUS bit).<br>This bit acts only on channels that have a complementary output. |

### TIM1_SMCR

Offset: `0x08`. Reset: `0x0000 0000`. [RM0490 ch 17.4.3](../../stm32c0-ref-manual.pdf#page=411).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:22 | Reserved | — | Reserved; preserve the reset value. |
| 21, 20, 6, 5, 4 | `TS` | rw | Trigger selection on C011: `00000`/`00001` connect to absent TIM15/TIM2 routes; `00010` TIM3 (ITR2); `00011` TIM17_OC1 (ITR3); `00100` TI1 edge detector; `00101` TI1FP1; `00110` TI2FP2; `00111` ETRF. Other encodings are reserved. Change only while unused, such as SMS = 0000 (Table 81). |
| 19:17 | Reserved | — | Reserved; preserve the reset value. |
| 16, 2, 1, 0 | `SMS` | rw | Slave mode selection.<br>`0000`: Slave mode disabled - if CEN = '1' then the prescaler is clocked directly by the internal clock.<br>`0001`: Encoder mode 1 - Counter counts up/down on TI1FP1 edge depending on TI2FP2 level.<br>`0010`: Encoder mode 2 - Counter counts up/down on TI2FP2 edge depending on TI1FP1 level.<br>`0011`: Encoder mode 3 - Counter counts up/down on both TI1FP1 and TI2FP2 edges depending on the level of the other input.<br>`0100`: Reset Mode - Rising edge of the selected trigger input (TRGI) reinitializes the counter and generates an update of the registers.<br>`0101`: Gated Mode - The counter clock is enabled when the trigger input (TRGI) is high. The counter stops (but is not reset) as soon as the trigger becomes low. Both start and stop of the counter are controlled.<br>`0110`: Trigger Mode - The counter starts at a rising edge of the trigger TRGI (but it is not reset). Only the start of the counter is controlled.<br>`0111`: External Clock Mode 1 - Rising edges of the selected trigger (TRGI) clock the counter.<br>`1000`: Combined reset + trigger mode - Rising edge of the selected trigger input (TRGI) reinitializes the counter, generates an update of the registers and starts the counter. Codes above 1000: Reserved.<br>When external signals are selected the active edge of the trigger signal (TRGI) is linked to the polarity selected on the external input (refer to ETP bit in TIMx_SMCR for tim_etr_in and CCxP/CCxNP bits in TIMx_CCER register for tim_ti1fp1 and tim_ti2fp2). The gated mode must not be used if TI1F_ED is selected as the trigger input (TS=00100). Indeed, TI1F_ED outputs 1 pulse for each transition on TI1F, whereas the gated mode checks the level of the trigger signal. The clock of the slave peripherals (timer, ADC, ..) receiving the TRGO or the TRGO2 signals must be enabled prior to receive events from the master timer, and the clock frequency (prescaler) must not be changed on-the-fly while triggers are received from the master timer. |
| 15 | `ETP` | rw | External trigger polarity.<br>`0`: ETR is non-inverted, active at high level or rising edge.<br>`1`: ETR is inverted, active at low level or falling edge.<br>This bit selects whether ETR or ETR is used for trigger operations |
| 14 | `ECE` | rw | External clock enable.<br>`0`: External clock mode 2 disabled<br>`1`: External clock mode 2 enabled. The counter is clocked by any active edge on the ETRF signal.<br>This bit enables External clock mode 2. Setting the ECE bit has the same effect as selecting external clock mode 1 with TRGI connected to ETRF (SMS=111 and TS=00111). It is possible to simultaneously use external clock mode 2 with the following slave modes: reset mode, gated mode and trigger mode. Nevertheless, TRGI must not be connected to ETRF in this case (TS bits must not be 00111). If external clock mode 1 and external clock mode 2 are enabled at the same time, the external clock input is ETRF. |
| 13:12 | `ETPS` | rw | External trigger prescaler.<br>`00`: Prescaler OFF<br>`01`: ETRP frequency divided by 2<br>`10`: ETRP frequency divided by 4<br>`11`: ETRP frequency divided by 8<br>External trigger signal ETRP frequency must be at most 1/4 of fCK_INT frequency. It is useful when inputting fast external clocks. |
| 11:8 | `ETF` | rw | External trigger filter.<br>`0000`: No filter, sampling is done at fDTS<br>`0001`: FSAMPLING=fCK_INT, N=2<br>`0010`: FSAMPLING=fCK_INT, N=4<br>`0011`: FSAMPLING=fCK_INT, N=8<br>`0100`: FSAMPLING=fDTS/2, N=6<br>`0101`: FSAMPLING=fDTS/2, N=8<br>`0110`: FSAMPLING=fDTS/4, N=6<br>`0111`: FSAMPLING=fDTS/4, N=8<br>`1000`: FSAMPLING=fDTS/8, N=6<br>`1001`: FSAMPLING=fDTS/8, N=8<br>`1010`: FSAMPLING=fDTS/16, N=5<br>`1011`: FSAMPLING=fDTS/16, N=6<br>`1100`: FSAMPLING=fDTS/16, N=8<br>`1101`: FSAMPLING=fDTS/32, N=5<br>`1110`: FSAMPLING=fDTS/32, N=6<br>`1111`: FSAMPLING=fDTS/32, N=8<br>This bit-field then defines the frequency used to sample ETRP signal and the length of the digital filter applied to ETRP. |
| 7 | `MSM` | rw | Master/slave mode.<br>`0`: No action<br>`1`: The effect of an event on the trigger input (TRGI) is delayed to allow a perfect synchronization between the current timer and its slaves (through TRGO). It is useful if we want to synchronize several timers on a single external event. |
| 3 | `OCCS` | rw | OCREF clear selection.<br>`0`: OCREF_CLR_INT is not connected (reserved configuration)<br>`1`: OCREF_CLR_INT is connected to ETRF<br>Select the OCREF clear source. |

### TIM1_DIER

Offset: `0x0C`. Reset: `0x0000`. [RM0490 ch 17.4.4](../../stm32c0-ref-manual.pdf#page=413).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14 | `TDE` | rw | Trigger DMA request enable.<br>`0`: Trigger DMA request disabled<br>`1`: Trigger DMA request enabled |
| 13 | `COMDE` | rw | COM DMA request enable.<br>`0`: COM DMA request disabled<br>`1`: COM DMA request enabled |
| 12 | `CC4DE` | rw | Capture/Compare 4 DMA request enable.<br>`0`: CC4 DMA request disabled<br>`1`: CC4 DMA request enabled |
| 11 | `CC3DE` | rw | Capture/Compare 3 DMA request enable.<br>`0`: CC3 DMA request disabled<br>`1`: CC3 DMA request enabled |
| 10 | `CC2DE` | rw | Capture/Compare 2 DMA request enable.<br>`0`: CC2 DMA request disabled<br>`1`: CC2 DMA request enabled |
| 9 | `CC1DE` | rw | Capture/Compare 1 DMA request enable.<br>`0`: CC1 DMA request disabled<br>`1`: CC1 DMA request enabled |
| 8 | `UDE` | rw | Update DMA request enable.<br>`0`: Update DMA request disabled<br>`1`: Update DMA request enabled |
| 7 | `BIE` | rw | Break interrupt enable.<br>`0`: Break interrupt disabled<br>`1`: Break interrupt enabled |
| 6 | `TIE` | rw | Trigger interrupt enable.<br>`0`: Trigger interrupt disabled<br>`1`: Trigger interrupt enabled |
| 5 | `COMIE` | rw | COM interrupt enable.<br>`0`: COM interrupt disabled<br>`1`: COM interrupt enabled |
| 4 | `CC4IE` | rw | Capture/Compare 4 interrupt enable.<br>`0`: CC4 interrupt disabled<br>`1`: CC4 interrupt enabled |
| 3 | `CC3IE` | rw | Capture/Compare 3 interrupt enable.<br>`0`: CC3 interrupt disabled<br>`1`: CC3 interrupt enabled |
| 2 | `CC2IE` | rw | Capture/Compare 2 interrupt enable.<br>`0`: CC2 interrupt disabled<br>`1`: CC2 interrupt enabled |
| 1 | `CC1IE` | rw | Capture/Compare 1 interrupt enable.<br>`0`: CC1 interrupt disabled<br>`1`: CC1 interrupt enabled |
| 0 | `UIE` | rw | Update interrupt enable.<br>`0`: Update interrupt disabled<br>`1`: Update interrupt enabled |

### TIM1_SR

Offset: `0x10`. Reset: `0x0000 0000`. [RM0490 ch 17.4.5](../../stm32c0-ref-manual.pdf#page=415).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:18 | Reserved | — | Reserved; preserve the reset value. |
| 17 | `CC6IF` | rc_w0 | Compare 6 interrupt flag.<br>Same behavior as CC1IF. (Channel 6 can only be configured as output) |
| 16 | `CC5IF` | rc_w0 | Compare 5 interrupt flag.<br>Same behavior as CC1IF. (Channel 5 can only be configured as output) |
| 15:14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | `SBIF` | rc_w0 | System Break interrupt flag.<br>`0`: No break event occurred.<br>`1`: An active level has been detected on the system break input. An interrupt is generated if BIE=1 in the TIMx_DIER register.<br>This flag is set by hardware as soon as the system break input goes active. It can be cleared by software if the system break input is not active. This flag must be reset to re-start PWM operation. |
| 12 | `CC4OF` | rc_w0 | Capture/Compare 4 overcapture flag.<br>Same behavior as CC1OF. |
| 11 | `CC3OF` | rc_w0 | Capture/Compare 3 overcapture flag.<br>Same behavior as CC1OF. |
| 10 | `CC2OF` | rc_w0 | Capture/Compare 2 overcapture flag.<br>Same behavior as CC1OF. |
| 9 | `CC1OF` | rc_w0 | Capture/Compare 1 overcapture flag.<br>`0`: No overcapture has been detected.<br>`1`: The counter value has been captured in TIMx_CCR1 register while CC1IF flag was already set<br>This flag is set by hardware only when the corresponding channel is configured in input capture mode. It is cleared by software by writing it to '0'. |
| 8 | `B2IF` | rc_w0 | Break 2 interrupt flag.<br>`0`: No break event occurred.<br>`1`: An active level has been detected on the break 2 input. An interrupt is generated if BIE=1 in the TIMx_DIER register.<br>This flag is set by hardware as soon as the break 2 input goes active. It can be cleared by software if the break 2 input is not active. |
| 7 | `BIF` | rc_w0 | Break interrupt flag.<br>`0`: No break event occurred.<br>`1`: An active level has been detected on the break input. An interrupt is generated if BIE=1 in the TIMx_DIER register.<br>This flag is set by hardware as soon as the break input goes active. It can be cleared by software if the break input is not active. |
| 6 | `TIF` | rc_w0 | Trigger interrupt flag.<br>`0`: No trigger event occurred.<br>`1`: Trigger interrupt pending.<br>This flag is set by hardware on the TRG trigger event (active edge detected on TRGI input when the slave mode controller is enabled in all modes but gated mode. It is set when the counter starts or stops when gated mode is selected. It is cleared by software. |
| 5 | `COMIF` | rc_w0 | COM interrupt flag.<br>`0`: No COM event occurred.<br>`1`: COM interrupt pending.<br>This flag is set by hardware on COM event (when Capture/compare Control bits - CCxE, CCxNE, OCxM - have been updated). It is cleared by software. |
| 4 | `CC4IF` | rc_w0 | Capture/Compare 4 interrupt flag.<br>Same behavior as CC1IF. |
| 3 | `CC3IF` | rc_w0 | Capture/Compare 3 interrupt flag.<br>Same behavior as CC1IF. |
| 2 | `CC2IF` | rc_w0 | Capture/Compare 2 interrupt flag.<br>Same behavior as CC1IF. |
| 1 | `CC1IF` | rc_w0 | Capture/Compare 1 interrupt flag.<br>`0`: No compare match / No input capture occurred<br>`1`: A compare match or an input capture occurred. If channel CC1 is configured as output: this flag is set when the content of the counter TIMx_CNT matches the content of the TIMx_CCR1 register. When the content of TIMx_CCR1 is greater than the content of TIMx_ARR, the CC1IF bit goes high on the counter overflow (in up-counting and up/down-counting modes) or underflow (in down- counting mode). There are 3 possible options for flag setting in center-aligned mode, refer to the CMS bits in the TIMx_CR1 register for the full description. If channel CC1 is configured as input: this bit is set when counter value has been captured in TIMx_CCR1 register (an edge has been detected on IC1, as per the edge sensitivity defined with the CC1P and CC1NP bits setting, in TIMx_CCER).<br>This flag is set by hardware. It is cleared by software (input capture or output compare mode) or by reading the TIMx_CCR1 register (input capture mode only). |
| 0 | `UIF` | rc_w0 | Update interrupt flag.<br>`0`: No update occurred.<br>`1`: Update interrupt pending. set by hardware when the registers are updated:<br>Set by hardware on an update event. It is cleared by software. – At overflow or underflow regarding the repetition counter value (update if repetition counter = 0) and if the UDIS=0 in the TIMx_CR1 register. – When CNT is reinitialized by software using the UG bit in TIMx_EGR register, if URS=0 and UDIS=0 in the TIMx_CR1 register. – When CNT is reinitialized by a trigger event (refer to ch 17.4.3: TIM1 slave mode control register (TIM1_SMCR)), if URS=0 and UDIS=0 in the TIMx_CR1 register. |

### TIM1_EGR

Offset: `0x14`. Reset: `0x0000`. [RM0490 ch 17.4.6](../../stm32c0-ref-manual.pdf#page=417).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:9 | Reserved | — | Reserved; preserve the reset value. |
| 8 | `B2G` | w | Break 2 generation.<br>`0`: No action<br>`1`: A break 2 event is generated. MOE bit is cleared and B2IF flag is set. Related interrupt can occur if enabled.<br>Set by software in order to generate an event, it is automatically cleared by hardware. |
| 7 | `BG` | w | Break generation.<br>`0`: No action<br>`1`: A break event is generated. MOE bit is cleared and BIF flag is set. Related interrupt or DMA transfer can occur if enabled.<br>Set by software in order to generate an event, it is automatically cleared by hardware. |
| 6 | `TG` | w | Trigger generation.<br>`0`: No action<br>`1`: The TIF flag is set in TIMx_SR register. Related interrupt or DMA transfer can occur if enabled.<br>Set by software in order to generate an event, it is automatically cleared by hardware. |
| 5 | `COMG` | w | Capture/Compare control update generation.<br>`0`: No action<br>`1`: When CCPC bit is set, it allows CCxE, CCxNE and OCxM bits to be updated.<br>This bit can be set by software, it is automatically cleared by hardware This bit acts only on channels having a complementary output. |
| 4 | `CC4G` | w | Capture/Compare 4 generation.<br>Same behavior as CC1G. |
| 3 | `CC3G` | w | Capture/Compare 3 generation.<br>Same behavior as CC1G. |
| 2 | `CC2G` | w | Capture/Compare 2 generation.<br>Same behavior as CC1G. |
| 1 | `CC1G` | w | Capture/Compare 1 generation.<br>`0`: No action<br>`1`: A capture/compare event is generated on channel 1: If channel CC1 is configured as output: CC1IF flag is set, Corresponding interrupt or DMA request is sent if enabled. If channel CC1 is configured as input: The current value of the counter is captured in TIMx_CCR1 register. The CC1IF flag is set, the corresponding interrupt or DMA request is sent if enabled. The CC1OF flag is set if the CC1IF flag was already high.<br>Set by software in order to generate an event, it is automatically cleared by hardware. |
| 0 | `UG` | w | Update generation.<br>`0`: No action<br>`1`: Reinitialize the counter and generates an update of the registers. The prescaler internal counter is also cleared (the prescaler ratio is not affected). The counter is cleared if the center-aligned mode is selected or if DIR=0 (upcounting), else it takes the auto-reload value (TIMx_ARR) if DIR=1 (downcounting).<br>This bit can be set by software, it is automatically cleared by hardware. |

### TIM1_CCMR1 — input capture

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 17.4.7](../../stm32c0-ref-manual.pdf#page=418).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:12 | `IC2F` | rw | Input capture 2 filter.<br>Same behavior as IC1F[3:0]. |
| 11:10 | `IC2PSC` | rw | Input capture 2 prescaler.<br>Same behavior as IC1PSC[1:0]. |
| 9:8 | `CC2S` | rw | Capture/Compare 2 selection.<br>`00`: CC2 channel is configured as output<br>`01`: CC2 channel is configured as input, IC2 is mapped on TI2<br>`10`: CC2 channel is configured as input, IC2 is mapped on TI1<br>`11`: CC2 channel is configured as input, IC2 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC2S bits are writable only when the channel is OFF (CC2E = '0' in TIMx_CCER). |
| 7:4 | `IC1F` | rw | Input capture 1 filter.<br>`0000`: No filter, sampling is done at fDTS<br>`0001`: FSAMPLING=fCK_INT, N=2<br>`0010`: FSAMPLING=fCK_INT, N=4<br>`0011`: FSAMPLING=fCK_INT, N=8<br>`0100`: FSAMPLING=fDTS/2, N=6<br>`0101`: FSAMPLING=fDTS/2, N=8<br>`0110`: FSAMPLING=fDTS/4, N=6<br>`0111`: FSAMPLING=fDTS/4, N=8<br>`1000`: FSAMPLING=fDTS/8, N=6<br>`1001`: FSAMPLING=fDTS/8, N=8<br>`1010`: FSAMPLING=fDTS/16, N=5<br>`1011`: FSAMPLING=fDTS/16, N=6<br>`1100`: FSAMPLING=fDTS/16, N=8<br>`1101`: FSAMPLING=fDTS/32, N=5<br>`1110`: FSAMPLING=fDTS/32, N=6<br>`1111`: FSAMPLING=fDTS/32, N=8<br>This bit-field defines the frequency used to sample TI1 input and the length of the digital filter applied to TI1. |
| 3:2 | `IC1PSC` | rw | Input capture 1 prescaler.<br>`00`: No prescaler, capture is done each time an edge is detected on the capture input<br>`01`: Capture is done once every 2 events<br>`10`: Capture is done once every 4 events<br>`11`: Capture is done once every 8 events<br>The prescaler is reset as soon as CC1E='0' (TIMx_CCER register). |
| 1:0 | `CC1S` | rw | Capture/Compare 1 Selection.<br>`00`: CC1 channel is configured as output<br>`01`: CC1 channel is configured as input, IC1 is mapped on TI1<br>`10`: CC1 channel is configured as input, IC1 is mapped on TI2<br>`11`: CC1 channel is configured as input, IC1 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC1S bits are writable only when the channel is OFF (CC1E = '0' in TIMx_CCER). |

### TIM1_CCMR1 — output compare

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 17.4.8](../../stm32c0-ref-manual.pdf#page=419).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:25 | Reserved | — | Reserved; preserve the reset value. |
| 24, 14:12 | `OC2M` | rw | Output Compare 2 mode.<br>Same behavior as OC1M[3:0]. |
| 23:17 | Reserved | — | Reserved; preserve the reset value. |
| 16, 6:4 | `OC1M` | rw | Output reference mode (including the noncontiguous high bit):<br>`0000` frozen; `0001` active on match; `0010` inactive on match; `0011` toggle; `0100` forced inactive; `0101` forced active.<br>`0110` PWM1: active while CNT &lt; CCR in up-counting; in down-counting inactive while CNT &gt; CCR. `0111` PWM2 reverses these levels.<br>`1000` retriggerable one-pulse mode 1; `1001` mode 2. A trigger restarts PWM1/PWM2 comparison; the update event restores the waiting level.<br>`1010`, `1011` reserved; `1100` combined PWM1 (OR with paired channel); `1101` combined PWM2 (AND); `1110` asymmetric PWM1; `1111` asymmetric PWM2 (paired reference selected by count direction). LOCK level 3 prevents changes with CC1S = 00. On complementary-output channels with CCPC = 1, COM events transfer the preloaded mode. |
| 15 | `OC2CE` | rw | Output Compare 2 clear enable.<br>Same behavior as OC1CE. |
| 11 | `OC2PE` | rw | Output Compare 2 preload enable.<br>Same behavior as OC1PE. |
| 10 | `OC2FE` | rw | Output Compare 2 fast enable.<br>Same behavior as OC1FE. |
| 9:8 | `CC2S` | rw | Capture/Compare 2 selection.<br>`00`: CC2 channel is configured as output<br>`01`: CC2 channel is configured as input, IC2 is mapped on TI2<br>`10`: CC2 channel is configured as input, IC2 is mapped on TI1<br>`11`: CC2 channel is configured as input, IC2 is mapped on TRC. This mode is working only if an internal trigger input is selected through the TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC2S bits are writable only when the channel is OFF (CC2E = '0' in TIMx_CCER). |
| 7 | `OC1CE` | rw | Output Compare 1 clear enable.<br>`0`: OC1Ref is not affected by the ocref_clr_int signal<br>`1`: OC1Ref is cleared as soon as a High level is detected on ocref_clr_int signal (OCREF_CLR input or ETRF input) |
| 3 | `OC1PE` | rw | Output Compare 1 preload enable.<br>`0`: Preload register on TIMx_CCR1 disabled. TIMx_CCR1 can be written at anytime, the new value is taken in account immediately.<br>`1`: Preload register on TIMx_CCR1 enabled. Read/Write operations access the preload register. TIMx_CCR1 preload value is loaded in the active register at each update event.<br>These bits can not be modified as long as LOCK level 3 has been programmed (LOCK bits in TIMx_BDTR register) and CC1S='00' (the channel is configured in output). |
| 2 | `OC1FE` | rw | Output Compare 1 fast enable.<br>`0`: CC1 behaves normally depending on counter and CCR1 values even when the trigger is ON. The minimum delay to activate CC1 output when an edge occurs on the trigger input is 5 clock cycles.<br>`1`: An active edge on the trigger input acts like a compare match on CC1 output. Then, OC is set to the compare level independently from the result of the comparison. Delay to sample the trigger input and to activate CC1 output is reduced to 3 clock cycles. OCFE acts only if the channel is configured in PWM1 or PWM2 mode.<br>It must be used in one-pulse mode (OPM bit set in TIMx_CR1 register), to have the output pulse starting as soon as possible after the starting trigger. |
| 1:0 | `CC1S` | rw | Capture/Compare 1 selection.<br>`00`: CC1 channel is configured as output<br>`01`: CC1 channel is configured as input, IC1 is mapped on TI1<br>`10`: CC1 channel is configured as input, IC1 is mapped on TI2<br>`11`: CC1 channel is configured as input, IC1 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC1S bits are writable only when the channel is OFF (CC1E = '0' in TIMx_CCER). |

### TIM1_CCMR2 — input capture

Offset: `0x1C`. Reset: `0x0000 0000`. [RM0490 ch 17.4.9](../../stm32c0-ref-manual.pdf#page=422).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:12 | `IC4F` | rw | Input capture 4 filter.<br>Same behavior as IC1F[3:0]. |
| 11:10 | `IC4PSC` | rw | Input capture 4 prescaler.<br>Same behavior as IC1PSC[1:0]. |
| 9:8 | `CC4S` | rw | Capture/Compare 4 selection.<br>`00`: CC4 channel is configured as output<br>`01`: CC4 channel is configured as input, IC4 is mapped on TI4<br>`10`: CC4 channel is configured as input, IC4 is mapped on TI3<br>`11`: CC4 channel is configured as input, IC4 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC4S bits are writable only when the channel is OFF (CC4E = '0' in TIMx_CCER). |
| 7:4 | `IC3F` | rw | Input capture 3 filter.<br>Same behavior as IC1F[3:0]. |
| 3:2 | `IC3PSC` | rw | Input capture 3 prescaler.<br>Same behavior as IC1PSC[1:0]. |
| 1:0 | `CC3S` | rw | Capture/compare 3 selection.<br>`00`: CC3 channel is configured as output<br>`01`: CC3 channel is configured as input, IC3 is mapped on TI3<br>`10`: CC3 channel is configured as input, IC3 is mapped on TI4<br>`11`: CC3 channel is configured as input, IC3 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC3S bits are writable only when the channel is OFF (CC3E = '0' in TIMx_CCER). |

### TIM1_CCMR2 — output compare

Offset: `0x1C`. Reset: `0x0000 0000`. [RM0490 ch 17.4.10](../../stm32c0-ref-manual.pdf#page=423).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:25 | Reserved | — | Reserved; preserve the reset value. |
| 24, 14:12 | `OC4M` | rw | Output compare 4 mode.<br>Same behavior as OC3M[3:0]. |
| 23:17 | Reserved | — | Reserved; preserve the reset value. |
| 16, 6:4 | `OC3M` | rw | Output compare 3 mode.<br>Same behavior as OC1M[3:0]. |
| 15 | `OC4CE` | rw | Output compare 4 clear enable.<br>Same behavior as OC1CE. |
| 11 | `OC4PE` | rw | Output compare 4 preload enable.<br>Same behavior as OC1PE. |
| 10 | `OC4FE` | rw | Output compare 4 fast enable.<br>Same behavior as OC1FE. |
| 9:8 | `CC4S` | rw | Capture/Compare 4 selection.<br>`00`: CC4 channel is configured as output<br>`01`: CC4 channel is configured as input, IC4 is mapped on TI4<br>`10`: CC4 channel is configured as input, IC4 is mapped on TI3<br>`11`: CC4 channel is configured as input, IC4 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC4S bits are writable only when the channel is OFF (CC4E = '0' in TIMx_CCER). |
| 7 | `OC3CE` | rw | Output compare 3 clear enable.<br>Same behavior as OC1CE. |
| 3 | `OC3PE` | rw | Output compare 3 preload enable.<br>Same behavior as OC1PE. |
| 2 | `OC3FE` | rw | Output compare 3 fast enable.<br>Same behavior as OC1FE. |
| 1:0 | `CC3S` | rw | Capture/Compare 3 selection.<br>`00`: CC3 channel is configured as output<br>`01`: CC3 channel is configured as input, IC3 is mapped on TI3<br>`10`: CC3 channel is configured as input, IC3 is mapped on TI4<br>`11`: CC3 channel is configured as input, IC3 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC3S bits are writable only when the channel is OFF (CC3E = '0' in TIMx_CCER). |

### TIM1_CCER

Offset: `0x20`. Reset: `0x0000 0000`. [RM0490 ch 17.4.11](../../stm32c0-ref-manual.pdf#page=424).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:22 | Reserved | — | Reserved; preserve the reset value. |
| 21 | `CC6P` | rw | Capture/Compare 6 output polarity.<br>Same behavior as CC1P. |
| 20 | `CC6E` | rw | Capture/Compare 6 output enable.<br>Same behavior as CC1E. |
| 19:18 | Reserved | — | Reserved; preserve the reset value. |
| 17 | `CC5P` | rw | Capture/Compare 5 output polarity.<br>Same behavior as CC1P. |
| 16 | `CC5E` | rw | Capture/Compare 5 output enable.<br>Same behavior as CC1E. |
| 15 | `CC4NP` | rw | Capture/Compare 4 complementary output polarity.<br>Same behavior as CC1NP. |
| 14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | `CC4P` | rw | Capture/Compare 4 output polarity.<br>Same behavior as CC1P. |
| 12 | `CC4E` | rw | Capture/Compare 4 output enable.<br>Same behavior as CC1E. |
| 11 | `CC3NP` | rw | Capture/Compare 3 complementary output polarity.<br>Same behavior as CC1NP. |
| 10 | `CC3NE` | rw | Capture/Compare 3 complementary output enable.<br>Same behavior as CC1NE. |
| 9 | `CC3P` | rw | Capture/Compare 3 output polarity.<br>Same behavior as CC1P. |
| 8 | `CC3E` | rw | Capture/Compare 3 output enable.<br>Same behavior as CC1E. |
| 7 | `CC2NP` | rw | Capture/Compare 2 complementary output polarity.<br>Same behavior as CC1NP. |
| 6 | `CC2NE` | rw | Capture/Compare 2 complementary output enable.<br>Same behavior as CC1NE. |
| 5 | `CC2P` | rw | Capture/Compare 2 output polarity.<br>Same behavior as CC1P. |
| 4 | `CC2E` | rw | Capture/Compare 2 output enable.<br>Same behavior as CC1E. |
| 3 | `CC1NP` | rw | Capture/Compare 1 complementary output polarity.<br>`0`: OC1N active high.<br>`1`: OC1N active low. CC1 channel configured as input: used in conjunction with CC1P to define the polarity of TI1FP1 and TI2FP1. Same behavior as CC1P.<br>CC1 channel configured as output: Not writable as soon as LOCK level 2 or 3 has been programmed (LOCK bits in TIMx_BDTR register) and CC1S="00" (channel configured as output). If the CCPC bit is set in the TIMx_CR2 register then the CC1NP active bit takes the new value from the preloaded bit only when a Commutation event is generated. |
| 2 | `CC1NE` | rw | Capture/Compare 1 complementary output enable.<br>`0`: Off - OC1N is not active. OC1N level is then function of MOE, OSSI, OSSR, OIS1, OIS1N and CC1E bits.<br>`1`: On - OC1N signal is output on the corresponding output pin depending on MOE, OSSI, OSSR, OIS1, OIS1N and CC1E bits. On channels having a complementary output, this bit is preloaded. If the CCPC bit is set in the TIMx_CR2 register then the CC1NE active bit takes the new value from the preloaded bit only when a Commutation event is generated. |
| 1 | `CC1P` | rw | Capture/Compare 1 output polarity.<br>`0`: OC1 active high (output mode) / Edge sensitivity selection (input mode, see below)<br>`1`: OC1 active low (output mode) / Edge sensitivity selection (input mode, see below) When CC1 channel is configured as input, both CC1NP/CC1P bits select the active polarity of TI1FP1 and TI2FP1 for trigger or capture operations. CC1NP=0, CC1P=0: non-inverted/rising edge. The circuit is sensitive to TIxFP1 rising edge (capture or trigger operations in reset, external clock or trigger mode), TIxFP1 is not inverted (trigger operation in gated mode or encoder mode). CC1NP=0, CC1P=1: inverted/falling edge. The circuit is sensitive to TIxFP1 falling edge (capture or trigger operations in reset, external clock or trigger mode), TIxFP1 is inverted (trigger operation in gated mode or encoder mode). CC1NP=1, CC1P=1: non-inverted/both edges/ The circuit is sensitive to both TIxFP1 rising and falling edges (capture or trigger operations in reset, external clock or trigger mode), TIxFP1is not inverted (trigger operation in gated mode). This configuration must not be used in encoder mode. CC1NP=1, CC1P=0: The configuration is reserved, it must not be used.<br>Not writable as soon as LOCK level 2 or 3 has been programmed (LOCK bits in TIMx_BDTR register). If the CCPC bit is set in the TIMx_CR2 register then the CC1P active bit takes the new value from the preloaded bit only when a Commutation event is generated. |
| 0 | `CC1E` | rw | Capture/Compare 1 output enable.<br>`0`: Capture mode disabled / OC1 is not active (see below)<br>`1`: Capture mode enabled / OC1 signal is output on the corresponding output pin When CC1 channel is configured as output, the OC1 level depends on MOE, OSSI, OSSR, OIS1, OIS1N and CC1NE bits, regardless of the CC1E bits state. Refer to Table 82 for details.<br>If the CCPC bit is set in the TIMx_CR2 register then the CC1E active bit takes the new value from the preloaded bit only when a Commutation event is generated. |

### TIM1_CNT

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 17.4.12](../../stm32c0-ref-manual.pdf#page=428).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `UIFCPY` | r | Read-only copy of SR.UIF; writes have no effect. Valid when CR1.UIFREMAP = 1. |
| 30:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `CNT` | rw | Counter value. |

### TIM1_PSC

Offset: `0x28`. Reset: `0x0000`. [RM0490 ch 17.4.13](../../stm32c0-ref-manual.pdf#page=428).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `PSC` | rw | Prescaler value.<br>The counter clock frequency (CK_CNT) is equal to fCK_PSC / (PSC[15:0] + 1). PSC contains the value to be loaded in the active prescaler register at each update event (including when the counter is cleared through UG bit of TIMx_EGR register or through trigger controller when configured in "reset mode"). |

### TIM1_ARR

Offset: `0x2C`. Reset: `0xFFFF`. [RM0490 ch 17.4.14](../../stm32c0-ref-manual.pdf#page=428).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `ARR` | rw | Auto-reload value.<br>Refer to the ch 17.3.1: Time-base unit on page 349 for more details about ARR update and behavior. The counter is blocked while the auto-reload value is null. |

### TIM1_RCR

Offset: `0x30`. Reset: `0x0000`. [RM0490 ch 17.4.15](../../stm32c0-ref-manual.pdf#page=429).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `REP` | rw | Repetition counter value.<br>Each time the REP_CNT related downcounter reaches zero, an update event is generated and it restarts counting from REP value. As REP_CNT is reloaded with REP value only at the repetition update event U_RC, any write to the TIMx_RCR register is not taken in account until the next repetition update event. It means in PWM mode (REP+1) corresponds to: the number of PWM periods in edge-aligned mode the number of half PWM period in center-aligned mode. |

### TIM1_CCR1

Offset: `0x34`. Reset: `0x0000`. [RM0490 ch 17.4.16](../../stm32c0-ref-manual.pdf#page=429).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `CCR1` | rw | Capture/Compare 1 value.<br>If channel CC1 is configured as output: CCR1 is the value to be loaded in the actual capture/compare 1 register (preload value). Else the preload value is copied in the active capture/compare 1 register when an update event occurs. The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signaled on OC1 output. If channel CC1 is configured as input: CR1 is the counter value transferred by the last input capture 1 event (IC1). The TIMx_CCR1 register is read-only and cannot be programmed. |

### TIM1_CCR2

Offset: `0x38`. Reset: `0x0000`. [RM0490 ch 17.4.17](../../stm32c0-ref-manual.pdf#page=430).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `CCR2` | rw | Capture/Compare 2 value.<br>The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signaled on OC2 output. If channel CC2 is configured as input: CCR2 is the counter value transferred by the last input capture 2 event (IC2). The TIMx_CCR2 register is read-only and cannot be programmed. |

### TIM1_CCR3

Offset: `0x3C`. Reset: `0x0000`. [RM0490 ch 17.4.18](../../stm32c0-ref-manual.pdf#page=430).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `CCR3` | rw | Capture/Compare value.<br>The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signalled on OC3 output. If channel CC3 is configured as input: CCR3 is the counter value transferred by the last input capture 3 event (IC3). The TIMx_CCR3 register is read-only and cannot be programmed. |

### TIM1_CCR4

Offset: `0x40`. Reset: `0x0000`. [RM0490 ch 17.4.19](../../stm32c0-ref-manual.pdf#page=431).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `CCR4` | rw | Capture/Compare value.<br>The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signalled on OC4 output. If channel CC4 is configured as input: CCR4 is the counter value transferred by the last input capture 4 event (IC4). The TIMx_CCR4 register is read-only and cannot be programmed. |

### TIM1_BDTR

Offset: `0x44`. Reset: `0x0000 0000`. [RM0490 ch 17.4.20](../../stm32c0-ref-manual.pdf#page=431).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | Reserved | — | Reserved; preserve the reset value. |
| 29 | `BK2BID` | rw | Break2 bidirectional.<br>Same behavior as BKBID. |
| 28 | `BKBID` | rw | Break Bidirectional.<br>`0`: Break input BRK in input mode<br>`1`: Break input BRK in bidirectional mode In the bidirectional mode (BKBID bit set to 1), the break input is configured both in input mode and in open drain output mode. Any active break event asserts a low logic level on the Break input to indicate an internal break event to external devices.<br>This bit cannot be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). Any write operation to this bit takes a delay of 1 APB clock cycle to become effective. |
| 27 | `BK2DSRM` | rw | Break2 Disarm.<br>Same behavior as BKDSRM. |
| 26 | `BKDSRM` | rw | Break Disarm.<br>`0`: Break input BRK is armed<br>`1`: Break input BRK is disarmed cleared by hardware when no break source is active. The BKDSRM bit must be set by software to release the bidirectional output control (open- drain output in Hi-Z state) and then be polled it until it is reset by hardware, indicating that the fault condition has disappeared.<br>Any write operation to this bit takes a delay of 1 APB clock cycle to become effective. |
| 25 | `BK2P` | rw | Break 2 polarity.<br>`0`: Break input BRK2 is active low<br>`1`: Break input BRK2 is active high<br>This bit cannot be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). Any write operation to this bit takes a delay of 1 APB clock cycle to become effective. |
| 24 | `BK2E` | rw | Break 2 enable.<br>`0`: Break input BRK2 disabled<br>`1`: Break input BRK2 enabled<br>The BRK2 must only be used with OSSR = OSSI = 1. This bit cannot be modified when LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). Any write operation to this bit takes a delay of 1 APB clock cycle to become effective. |
| 23:20 | `BK2F` | rw | Break 2 filter.<br>`0000`: No filter, BRK2 acts asynchronously<br>`0001`: FSAMPLING=fCK_INT, N=2<br>`0010`: FSAMPLING=fCK_INT, N=4<br>`0011`: FSAMPLING=fCK_INT, N=8<br>`0100`: FSAMPLING=fDTS/2, N=6<br>`0101`: FSAMPLING=fDTS/2, N=8<br>`0110`: FSAMPLING=fDTS/4, N=6<br>`0111`: FSAMPLING=fDTS/4, N=8<br>`1000`: FSAMPLING=fDTS/8, N=6<br>`1001`: FSAMPLING=fDTS/8, N=8<br>`1010`: FSAMPLING=fDTS/16, N=5<br>`1011`: FSAMPLING=fDTS/16, N=6<br>`1100`: FSAMPLING=fDTS/16, N=8<br>`1101`: FSAMPLING=fDTS/32, N=5<br>`1110`: FSAMPLING=fDTS/32, N=6<br>`1111`: FSAMPLING=fDTS/32, N=8<br>This bit-field defines the frequency used to sample BRK2 input and the length of the digital filter applied to BRK2. This bit cannot be modified when LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). |
| 19:16 | `BKF` | rw | Break filter.<br>`0000`: No filter, BRK acts asynchronously<br>`0001`: FSAMPLING=fCK_INT, N=2<br>`0010`: FSAMPLING=fCK_INT, N=4<br>`0011`: FSAMPLING=fCK_INT, N=8<br>`0100`: FSAMPLING=fDTS/2, N=6<br>`0101`: FSAMPLING=fDTS/2, N=8<br>`0110`: FSAMPLING=fDTS/4, N=6<br>`0111`: FSAMPLING=fDTS/4, N=8<br>`1000`: FSAMPLING=fDTS/8, N=6<br>`1001`: FSAMPLING=fDTS/8, N=8<br>`1010`: FSAMPLING=fDTS/16, N=5<br>`1011`: FSAMPLING=fDTS/16, N=6<br>`1100`: FSAMPLING=fDTS/16, N=8<br>`1101`: FSAMPLING=fDTS/32, N=5<br>`1110`: FSAMPLING=fDTS/32, N=6<br>`1111`: FSAMPLING=fDTS/32, N=8<br>This bit-field defines the frequency used to sample BRK input and the length of the digital filter applied to BRK. This bit cannot be modified when LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). |
| 15 | `MOE` | rw | Main output enable.<br>`0`: In response to a break 2 event. OC and OCN outputs are disabled In response to a break event or if MOE is written to 0: OC and OCN outputs are disabled or forced to idle state depending on the OSSI bit.<br>`1`: OC and OCN outputs are enabled if their respective enable bits are set (CCxE, CCxNE in TIMx_CCER register). See OC/OCN enable description for more details (ch 17.4.11: TIM1 capture/compare enable register (TIM1_CCER)).<br>Cleared asynchronously by hardware as soon as one of the break inputs is active (BRK or BRK2). It is set by software or automatically depending on the AOE bit. It is acting only on the channels which are configured in output. |
| 14 | `AOE` | rw | Automatic output enable.<br>`0`: MOE can be set only by software<br>`1`: MOE can be set by software or automatically at the next update event (if none of the break inputs BRK and BRK2 is active)<br>This bit can not be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). |
| 13 | `BKP` | rw | Break polarity.<br>`0`: Break input BRK is active low<br>`1`: Break input BRK is active high<br>This bit can not be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). Any write operation to this bit takes a delay of 1 APB clock cycle to become effective. |
| 12 | `BKE` | rw | Break enable.<br>`0`: Break function disabled<br>`1`: Break function enabled<br>This bit enables the complete break protection (including all sources connected to bk_acth and BRK sources, as per Figure 100: Break and Break2 circuitry overview). This bit cannot be modified when LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). Any write operation to this bit takes a delay of 1 APB clock cycle to become effective. |
| 11 | `OSSR` | rw | Off-state selection for Run mode.<br>`0`: When inactive, OC/OCN outputs are disabled (the timer releases the output control which is taken over by the GPIO logic, which forces a Hi-Z state).<br>`1`: When inactive, OC/OCN outputs are enabled with their inactive level as soon as CCxE=1 or CCxNE=1 (the output is still controlled by the timer).<br>Used when MOE=1 on channels having a complementary output which are configured as outputs. This bit can not be modified as soon as the LOCK level 2 has been programmed (LOCK bits in TIMx_BDTR register). |
| 10 | `OSSI` | rw | Off-state selection for Idle mode.<br>`0`: When inactive, OC/OCN outputs are disabled (the timer releases the output control which is taken over by the GPIO logic and which imposes a Hi-Z state).<br>`1`: When inactive, OC/OCN outputs are first forced with their inactive level then forced to their idle level after the deadtime. The timer maintains its control over the output.<br>Used when MOE=0 due to a break event or by a software write, on channels configured as outputs. This bit can not be modified as soon as the LOCK level 2 has been programmed (LOCK bits in TIMx_BDTR register). |
| 9:8 | `LOCK` | rw | Lock configuration.<br>`00`: LOCK OFF - No bit is write protected.<br>`01`: LOCK Level 1 = DTG bits in TIMx_BDTR register, OISx and OISxN bits in TIMx_CR2 register and BK2BID, BKBID, BK2DSRM, BKDSRM, BK2P, BK2E, BK2F[3:0], BKF[3:0], AOE, BKP, BKE, OSSI, OSSR and DTG[7:0] bits in TIMx_BDTR register can no longer be written.<br>`10`: LOCK Level 2 = LOCK Level 1 + CC Polarity bits (CCxP/CCxNP bits in TIMx_CCER register, as long as the related channel is configured in output through the CCxS bits) as well as OSSR and OSSI bits can no longer be written.<br>`11`: LOCK Level 3 = LOCK Level 2 + CC Control bits (OCxM and OCxPE bits in TIMx_CCMRx registers, as long as the related channel is configured in output through the CCxS bits) can no longer be written.<br>These bits offer a write protection against software errors. The LOCK bits can be written only once after the reset. Once the TIMx_BDTR register has been written, their content is frozen until the next reset. |
| 7:0 | `DTG` | rw | Dead-time generator setup.<br>DTG[7:5] = 0xx =&gt; DT = DTG[7:0] x tDTG with tDTG = tDTS. DTG[7:5] = 10x =&gt; DT = (64 + DTG[5:0]) x tDTG with tDTG = 2 x tDTS. DTG[7:5] = 110 =&gt; DT = (32 + DTG[4:0]) x tDTG with tDTG = 8 x tDTS. DTG[7:5] = 111 =&gt; DT = (32 + DTG[4:0]) x tDTG with tDTG = 16 x tDTS. Example if tDTS = 125 ns (8 MHz), dead-time possible values are: 0 to 15875 ns by 125 ns steps, 16 μs to 31750 ns by 250 ns steps, 32 μs to 63 μs by 1 μs steps, 64 μs to 126 μs by 2 μs steps This bit-field can not be modified as long as LOCK level 1, 2 or 3 has been programmed (LOCK bits in TIMx_BDTR register). |

### TIM1_DCR

Offset: `0x48`. Reset: `0x0000`. [RM0490 ch 17.4.21](../../stm32c0-ref-manual.pdf#page=435).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:13 | Reserved | — | Reserved; preserve the reset value. |
| 12:8 | `DBL` | rw | DMA burst length.<br>`00000`: 1 transfer<br>`00001`: 2 transfers<br>`00010`: 3 transfers ..<br>`10001`: 18 transfers Example: Let us consider the following transfer: DBL = 7 bytes & DBA = TIMx_CR1.<br>This 5-bit vector defines the length of DMA transfers (the timer recognizes a burst transfer when a read or a write access is done to the TIMx_DMAR address), i.e. the number of transfers. |
| 7:5 | Reserved | — | Reserved; preserve the reset value. |
| 4:0 | `DBA` | rw | DMA base address.<br>`00000`: TIMx_CR1,<br>`00001`: TIMx_CR2,<br>`00010`: TIMx_SMCR, ..<br>This 5-bits vector defines the base-address for DMA transfers (when read/write access are done through the TIMx_DMAR address). |

### TIM1_DMAR

Offset: `0x4C`. Reset: `0x0000 0000`. [RM0490 ch 17.4.22](../../stm32c0-ref-manual.pdf#page=436).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `DMAB` | rw | DMA register for burst accesses.<br>A read or write operation to the DMAR register accesses the register located at the address (TIMx_CR1 address) + (DBA + DMA index) x 4 where TIMx_CR1 address is the address of the control register 1, DBA is the DMA base address configured in TIMx_DCR register, DMA index is automatically controlled by the DMA transfer, and ranges from 0 to DBL (DBL configured in TIMx_DCR). |

### TIM1_CCMR3 — output compare

Offset: `0x54`. Reset: `0x0000 0000`. [RM0490 ch 17.4.23](../../stm32c0-ref-manual.pdf#page=437).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:25 | Reserved | — | Reserved; preserve the reset value. |
| 24, 14, 13, 12 | `OC6M` | rw | Output compare 6 mode.<br>Same behavior as OC1M. |
| 23:17 | Reserved | — | Reserved; preserve the reset value. |
| 16, 6, 5, 4 | `OC5M` | rw | Output compare 5 mode.<br>Same behavior as OC1M. |
| 15 | `OC6CE` | rw | Output compare 6 clear enable.<br>Same behavior as OC1CE. |
| 11 | `OC6PE` | rw | Output compare 6 preload enable.<br>Same behavior as OC1PE. |
| 10 | `OC6FE` | rw | Output compare 6 fast enable.<br>Same behavior as OC1FE. |
| 9:8 | Reserved | — | Reserved; preserve the reset value. |
| 7 | `OC5CE` | rw | Output compare 5 clear enable.<br>Same behavior as OC1CE. |
| 3 | `OC5PE` | rw | Output compare 5 preload enable.<br>Same behavior as OC1PE. |
| 2 | `OC5FE` | rw | Output compare 5 fast enable.<br>Same behavior as OC1FE. |
| 1:0 | Reserved | — | Reserved; preserve the reset value. |

### TIM1_CCR5

Offset: `0x58`. Reset: `0x0000 0000`. [RM0490 ch 17.4.24](../../stm32c0-ref-manual.pdf#page=438).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `GC5C3` | rw | Group Channel 5 and Channel 3.<br>`0`: No effect of OC5REF on OC3REFC<br>`1`: OC3REFC is the logical AND of OC3REFC and OC5REF This bit can either have immediate effect or be preloaded and taken into account after an update event (if preload feature is selected in TIMxCCMR2).<br>Distortion on Channel 3 output: |
| 30 | `GC5C2` | rw | Group Channel 5 and Channel 2.<br>`0`: No effect of OC5REF on OC2REFC<br>`1`: OC2REFC is the logical AND of OC2REFC and OC5REF This bit can either have immediate effect or be preloaded and taken into account after an update event (if preload feature is selected in TIMxCCMR1).<br>Distortion on Channel 2 output: |
| 29 | `GC5C1` | rw | Group Channel 5 and Channel 1.<br>`0`: No effect of OC5REF on OC1REFC5<br>`1`: OC1REFC is the logical AND of OC1REFC and OC5REF This bit can either have immediate effect or be preloaded and taken into account after an update event (if preload feature is selected in TIMxCCMR1).<br>Distortion on Channel 1 output: |
| 28:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `CCR5` | rw | Capture/Compare 5 value.<br>The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signaled on OC5 output. |

### TIM1_CCR6

Offset: `0x5C`. Reset: `0x0000`. [RM0490 ch 17.4.25](../../stm32c0-ref-manual.pdf#page=439).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `CCR6` | rw | Capture/Compare 6 value.<br>The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signaled on OC6 output. |

### TIM1_AF1

Offset: `0x60`. Reset: `0x0000 0001`. [RM0490 ch 17.4.26](../../stm32c0-ref-manual.pdf#page=439).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:18 | Reserved | — | Reserved; preserve the reset value. |
| 17:14 | `ETRSEL` | rw | ETR source selection.<br>`0000`: ETR legacy mode<br>`0011`: ADC1 AWD1<br>`0100`: ADC1 AWD2<br>`0101`: ADC1 AWD3<br>`Others`: Reserved<br>These bits select the ETR input source. These bits can not be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). |
| 13:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `BKINP` | rw | BRK BKIN input polarity.<br>`0`: BKIN input polarity is not inverted (active low if BKP=0, active high if BKP=1)<br>`1`: BKIN input polarity is inverted (active high if BKP=0, active low if BKP=1)<br>It must be programmed together with the BKP polarity bit. This bit can not be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). |
| 8:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `BKINE` | rw | BRK BKIN input enable.<br>`0`: BKIN input disabled<br>`1`: BKIN input enabled<br>This bit enables the BKIN alternate function input for the timer's BRK input. This bit can not be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). Refer to Figure 79: TIM1 ETR input circuitry and to Figure 100: Break and Break2 circuitry overview. |

### TIM1_AF2

Offset: `0x64`. Reset: `0x0000 0001`. [RM0490 ch 17.4.27](../../stm32c0-ref-manual.pdf#page=440).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `BK2INP` | rw | BRK2 BKIN2 input polarity.<br>`0`: BKIN2 input polarity is not inverted (active low if BK2P=0, active high if BK2P=1)<br>`1`: BKIN2 input polarity is inverted (active high if BK2P=0, active low if BK2P=1)<br>It must be programmed together with the BK2P polarity bit. This bit can not be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). |
| 8:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `BK2INE` | rw | BRK2 BKIN input enable.<br>`0`: BKIN2 input disabled<br>`1`: BKIN2 input enabled<br>This bit enables the BKIN2 alternate function input for the timer's BRK2 input. This bit can not be modified as long as LOCK level 1 has been programmed (LOCK bits in TIMx_BDTR register). Refer to Figure 100: Break and Break2 circuitry overview. |

### TIM1_TISEL

Offset: `0x68`. Reset: `0x0000 0000`. [RM0490 ch 17.4.28](../../stm32c0-ref-manual.pdf#page=441).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | Reserved | — | Reserved; preserve the reset value. |
| 27:24 | `TI4SEL` | rw | Selects TI4[0] to TI4[15] input.<br>`0000`: TIM1_CH4 input<br>`Others`: Reserved |
| 23:20 | Reserved | — | Reserved; preserve the reset value. |
| 19:16 | `TI3SEL` | rw | Selects TI3[0] to TI3[15] input.<br>`0000`: TIM1_CH3 input<br>`Others`: Reserved |
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11:8 | `TI2SEL` | rw | Selects TI2[0] to TI2[15] input.<br>`0000`: TIM1_CH2 input<br>`Others`: Reserved |
| 7:4 | Reserved | — | Reserved; preserve the reset value. |
| 3:0 | `TI1SEL` | rw | Selects TI1[0] to TI1[15] input.<br>`0000`: TIM1_CH1 input<br>`Others`: Reserved |

[Reference index](../README.md)
