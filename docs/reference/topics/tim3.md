# TIM3 — register reference

In the register names below, `x = 3`. TIM2 and its 32-bit fields are absent. TIM3 is 16-bit (DS13866 p21).

Base: `0x40000400`. Device timer capabilities are compared in DS13866 Table 7.

Use the register table below for CR1, interrupt/status/event controls, CNT, PSC, ARR and the timer's capture/compare registers. Read the preload/update rules before assuming a write changes an active counter immediately.

For a simple periodic timer, follow: clock source → prescaler/period → update event and flags → interrupt or output configuration → counter enable. This is a navigation checklist; the detailed chapter defines the exact sequence and constraints.

Compare supported modes and channels in the [device timer table](device.md#timers).

See [common timer field tables](timers.md) for CR1, prescaler, period, update and PWM settings.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [TIMx_CR1](#timx_cr1) | Configure counting, update events, preload and clock division. | ch 18.4.1 |
| [TIMx_CR2](#timx_cr2) | Configure trigger outputs and additional channel/output controls. | ch 18.4.2 |
| [TIMx_SMCR](#timx_smcr) | Select slave mode, synchronization trigger and external clock filtering. | ch 18.4.3 |
| [TIMx_DIER](#timx_dier) | Enable timer interrupt and supported DMA requests. | ch 18.4.4 |
| [TIMx_SR](#timx_sr) | Read and acknowledge timer event flags. | ch 18.4.5 |
| [TIMx_EGR](#timx_egr) | Generate update, capture/compare and other supported events in software. | ch 18.4.6 |
| [TIMx_CCMR1 — input capture](#timx_ccmr1--input-capture) | Configure channel 1–2 capture inputs, filters and prescalers. | ch 18.4.7 |
| [TIMx_CCMR1 — output compare](#timx_ccmr1--output-compare) | Configure channel 1–2 output-compare/PWM modes and preload. | ch 18.4.8 |
| [TIMx_CCMR2 — input capture](#timx_ccmr2--input-capture) | Configure channel 3–4 capture inputs, filters and prescalers. | ch 18.4.9 |
| [TIMx_CCMR2 — output compare](#timx_ccmr2--output-compare) | Configure channel 3–4 output-compare/PWM modes and preload. | ch 18.4.10 |
| [TIMx_CCER](#timx_ccer) | Enable channels and select capture/output polarity. | ch 18.4.11 |
| [TIMx_CNT — UIFREMAP = 0](#timx_cnt--uifremap--0) | Read or set the running counter. | ch 18.4.12 |
| [TIMx_CNT — UIFREMAP = 1](#timx_cnt--uifremap--1) | Read or set the running counter. Includes the update-flag copy. | ch 18.4.13 |
| [TIMx_PSC](#timx_psc) | Set the counter clock prescaler. | ch 18.4.14 |
| [TIMx_ARR](#timx_arr) | Set the counter period/auto-reload value. | ch 18.4.15 |
| [TIMx_CCR1](#timx_ccr1) | Read the captured count or set the compare value for channel 1. | ch 18.4.16 |
| [TIMx_CCR2](#timx_ccr2) | Read the captured count or set the compare value for channel 2. | ch 18.4.17 |
| [TIMx_CCR3](#timx_ccr3) | Read the captured count or set the compare value for channel 3. | ch 18.4.18 |
| [TIMx_CCR4](#timx_ccr4) | Read the captured count or set the compare value for channel 4. | ch 18.4.19 |
| [TIMx_DCR](#timx_dcr) | Select the register range for timer DMA bursts. | ch 18.4.20 |
| [TIMx_DMAR](#timx_dmar) | Access timer registers through the DMA-burst interface. | ch 18.4.21 |
| [TIM3_AF1](#tim3_af1) | Select alternate trigger or break-input routing. | ch 18.4.23 |
| [TIM3_TISEL](#tim3_tisel) | Select the signal connected to each timer input. | ch 18.4.25 |

## Registers

### TIMx_CR1

Offset: `0x00`. Reset: `0x0000`. [RM0490 ch 18.4.1](../../stm32c0-ref-manual.pdf#page=490).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11 | `UIFREMAP` | rw | UIF status bit remapping.<br>`0`: No remapping. UIF status bit is not copied to TIMx_CNT register bit 31.<br>`1`: Remapping enabled. UIF status bit is copied to TIMx_CNT register bit 31. |
| 10 | Reserved | — | Reserved; preserve the reset value. |
| 9:8 | `CKD` | rw | Clock division.<br>`00`: TDTS = tCK_INT<br>`01`: TDTS = 2 × tCK_INT<br>`10`: TDTS = 4 × tCK_INT<br>`11`: Reserved<br>This bit-field indicates the division ratio between the timer clock (CK_INT) frequency and sampling clock used by the digital filters (ETR, TIx), |
| 7 | `ARPE` | rw | Auto-reload preload enable.<br>`0`: TIMx_ARR register is not buffered<br>`1`: TIMx_ARR register is buffered |
| 6:5 | `CMS` | rw | Center-aligned mode selection.<br>`00`: Edge-aligned mode. The counter counts up or down depending on the direction bit (DIR).<br>`01`: Center-aligned mode 1. The counter counts up and down alternatively. Output compare interrupt flags of channels configured in output (CCxS=00 in TIMx_CCMRx register) are set only when the counter is counting down.<br>`10`: Center-aligned mode 2. The counter counts up and down alternatively. Output compare interrupt flags of channels configured in output (CCxS=00 in TIMx_CCMRx register) are set only when the counter is counting up.<br>`11`: Center-aligned mode 3. The counter counts up and down alternatively. Output compare interrupt flags of channels configured in output (CCxS=00 in TIMx_CCMRx register) are set both when the counter is counting up or down.<br>It is not allowed to switch from edge-aligned mode to center-aligned mode as long as the counter is enabled (CEN=1) |
| 4 | `DIR` | rw | Direction.<br>`0`: Counter used as upcounter<br>`1`: Counter used as downcounter<br>Read only when the timer is configured in Center-aligned mode or Encoder mode. |
| 3 | `OPM` | rw | One-pulse mode.<br>`0`: Counter is not stopped at update event<br>`1`: Counter stops counting at the next update event (clearing the bit CEN) |
| 2 | `URS` | rw | Update request source.<br>`0`: Any of the following events generate an update interrupt or DMA request if enabled. These events can be:<br>`1`: Only counter overflow/underflow generates an update interrupt or DMA request if enabled.<br>Software-controlled to select the UEV event sources. |
| 1 | `UDIS` | rw | Update disable.<br>`0`: UEV enabled. The Update (UEV) event is generated by one of the following events:<br>`1`: UEV disabled. The Update event is not generated, shadow registers keep their value (ARR, PSC, CCRx). However the counter and the prescaler are reinitialized if the UG bit is set or if a hardware reset is received from the slave mode controller.<br>Software-controlled to enable/disable UEV event generation. |
| 0 | `CEN` | rw | Counter enable.<br>`0`: Counter disabled<br>`1`: Counter enabled<br>External clock, gated mode and encoder mode can work only if the CEN bit has been previously set by software. CEN is cleared automatically in one-pulse mode, when an update event occurs. |

### TIMx_CR2

Offset: `0x04`. Reset: `0x0000`. [RM0490 ch 18.4.2](../../stm32c0-ref-manual.pdf#page=491).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:8 | Reserved | — | Reserved; preserve the reset value. |
| 7 | `TI1S` | rw | TI1 selection.<br>`0`: The TIMx_CH1 pin is connected to TI1 input<br>`1`: The TIMx_CH1, CH2 and CH3 pins are connected to the TI1 input (XOR combination) See also ch 17.3.25: Interfacing with Hall sensors on page 398 |
| 6:4 | `MMS` | rw | Master mode selection.<br>`000`: Reset - the UG bit from the TIMx_EGR register is used as trigger output (TRGO). If the reset is generated by the trigger input (slave mode controller configured in reset mode) then the signal on TRGO is delayed compared to the actual reset.<br>`001`: Enable - the Counter enable signal, CNT_EN, is used as trigger output (TRGO). It is useful to start several timers at the same time or to control a window in which a slave timer is enabled. The Counter Enable signal is generated by a logic AND between CEN control bit and the trigger input when configured in gated mode. When the Counter Enable signal is controlled by the trigger input, there is a delay on TRGO, except if the master/slave mode is selected (see the MSM bit description in TIMx_SMCR register).<br>`010`: Update - The update event is selected as trigger output (TRGO). For instance a master timer can then be used as a prescaler for a slave timer.<br>`011`: Compare Pulse - The trigger output send a positive pulse when the CC1IF flag is to be set (even if it was already high), as soon as a capture or a compare match occurred. (TRGO)<br>`100`: Compare - OC1REFC signal is used as trigger output (TRGO)<br>`101`: Compare - OC2REFC signal is used as trigger output (TRGO)<br>`110`: Compare - OC3REFC signal is used as trigger output (TRGO)<br>`111`: Compare - OC4REFC signal is used as trigger output (TRGO)<br>These bits permit to select the information to be sent in master mode to slave timers for synchronization (TRGO). The clock of the slave timer or ADC must be enabled prior to receive events from the master timer, and must not be changed on-the-fly while triggers are received from the master timer. |
| 3 | `CCDS` | rw | Capture/compare DMA selection.<br>`0`: CCx DMA request sent when CCx event occurs<br>`1`: CCx DMA requests sent when update event occurs |
| 2:0 | Reserved | — | Reserved; preserve the reset value. |

### TIMx_SMCR

Offset: `0x08`. Reset: `0x0000 0000`. [RM0490 ch 18.4.3](../../stm32c0-ref-manual.pdf#page=493).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:22 | Reserved | — | Reserved; preserve the reset value. |
| 21, 20, 6, 5, 4 | `TS` | rw | Trigger selection on C011: `00000` TIM1 (ITR0); `00001`/`00010` connect to absent TIM2/TIM15 routes; `00011` TIM14_OC1 (ITR3); `00100` TI1 edge detector; `00101` TI1FP1; `00110` TI2FP2; `00111` ETRF. The family field description also names ITR4–ITR8 at `01000`–`01100`, but Table 85 provides no mapping for them; do not assume a usable route. Other encodings are reserved. Change only while unused, such as SMS = 0000. |
| 19:17 | Reserved | — | Reserved; preserve the reset value. |
| 16, 2, 1, 0 | `SMS` | rw | Slave mode selection.<br>`0000`: Slave mode disabled - if CEN = '1 then the prescaler is clocked directly by the internal clock.<br>`0001`: Encoder mode 1 - Counter counts up/down on TI1FP1 edge depending on TI2FP2 level.<br>`0010`: Encoder mode 2 - Counter counts up/down on TI2FP2 edge depending on TI1FP1 level.<br>`0011`: Encoder mode 3 - Counter counts up/down on both TI1FP1 and TI2FP2 edges depending on the level of the other input.<br>`0100`: Reset Mode - Rising edge of the selected trigger input (TRGI) reinitializes the counter and generates an update of the registers.<br>`0101`: Gated Mode - The counter clock is enabled when the trigger input (TRGI) is high. The counter stops (but is not reset) as soon as the trigger becomes low. Both start and stop of the counter are controlled.<br>`0110`: Trigger Mode - The counter starts at a rising edge of the trigger TRGI (but it is not reset). Only the start of the counter is controlled.<br>`0111`: External Clock Mode 1 - Rising edges of the selected trigger (TRGI) clock the counter.<br>`1000`: Combined reset + trigger mode - Rising edge of the selected trigger input (TRGI) reinitializes the counter, generates an update of the registers and starts the counter.<br>When external signals are selected the active edge of the trigger signal (TRGI) is linked to the polarity selected on the external input (see Input Control register and Control Register description. The gated mode must not be used if TI1F_ED is selected as the trigger input (TS=00100). Indeed, TI1F_ED outputs 1 pulse for each transition on TI1F, whereas the gated mode checks the level of the trigger signal. The clock of the slave peripherals (timer, ADC, ..) receiving the TRGO or the TRGO2 signals must be enabled prior to receive events from the master timer, and the clock frequency (prescaler) must not be changed on-the-fly while triggers are received from the master timer. |
| 15 | `ETP` | rw | External trigger polarity.<br>`0`: ETR is non-inverted, active at high level or rising edge<br>`1`: ETR is inverted, active at low level or falling edge<br>This bit selects whether ETR or ETR is used for trigger operations |
| 14 | `ECE` | rw | External clock enable.<br>`0`: External clock mode 2 disabled<br>`1`: External clock mode 2 enabled. The counter is clocked by any active edge on the ETRF signal.<br>This bit enables External clock mode 2. Setting the ECE bit has the same effect as selecting external clock mode 1 with TRGI connected to ETRF (SMS=111 and TS=00111). It is possible to simultaneously use external clock mode 2 with the following slave modes: reset mode, gated mode and trigger mode. Nevertheless, TRGI must not be connected to ETRF in this case (TS bits must not be 00111). If external clock mode 1 and external clock mode 2 are enabled at the same time, the external clock input is ETRF. |
| 13:12 | `ETPS` | rw | External trigger prescaler.<br>`00`: Prescaler OFF<br>`01`: ETRP frequency divided by 2<br>`10`: ETRP frequency divided by 4<br>`11`: ETRP frequency divided by 8<br>External trigger signal ETRP frequency must be at most 1/4 of CK_INT frequency. It is useful when inputting fast external clocks. |
| 11:8 | `ETF` | rw | External trigger filter.<br>`0000`: No filter, sampling is done at fDTS<br>`0001`: FSAMPLING=fCK_INT, N=2<br>`0010`: FSAMPLING=fCK_INT, N=4<br>`0011`: FSAMPLING=fCK_INT, N=8<br>`0100`: FSAMPLING=fDTS/2, N=6<br>`0101`: FSAMPLING=fDTS/2, N=8<br>`0110`: FSAMPLING=fDTS/4, N=6<br>`0111`: FSAMPLING=fDTS/4, N=8<br>`1000`: FSAMPLING=fDTS/8, N=6<br>`1001`: FSAMPLING=fDTS/8, N=8<br>`1010`: FSAMPLING=fDTS/16, N=5<br>`1011`: FSAMPLING=fDTS/16, N=6<br>`1100`: FSAMPLING=fDTS/16, N=8<br>`1101`: FSAMPLING=fDTS/32, N=5<br>`1110`: FSAMPLING=fDTS/32, N=6<br>`1111`: FSAMPLING=fDTS/32, N=8<br>This bit-field then defines the frequency used to sample ETRP signal and the length of the digital filter applied to ETRP. |
| 7 | `MSM` | rw | Master/Slave mode.<br>`0`: No action<br>`1`: The effect of an event on the trigger input (TRGI) is delayed to allow a perfect synchronization between the current timer and its slaves (through TRGO). It is useful if we want to synchronize several timers on a single external event. |
| 3 | `OCCS` | rw | OCREF clear selection.<br>`0`: OCREF_CLR_INT is unconnected.<br>`1`: OCREF_CLR_INT is connected to ETRF<br>Select the OCREF clear source |

### TIMx_DIER

Offset: `0x0C`. Reset: `0x0000`. [RM0490 ch 18.4.4](../../stm32c0-ref-manual.pdf#page=496).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14 | `TDE` | rw | Trigger DMA request enable.<br>`0`: Trigger DMA request disabled.<br>`1`: Trigger DMA request enabled. |
| 13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `CC4DE` | rw | Capture/Compare 4 DMA request enable.<br>`0`: CC4 DMA request disabled.<br>`1`: CC4 DMA request enabled. |
| 11 | `CC3DE` | rw | Capture/Compare 3 DMA request enable.<br>`0`: CC3 DMA request disabled.<br>`1`: CC3 DMA request enabled. |
| 10 | `CC2DE` | rw | Capture/Compare 2 DMA request enable.<br>`0`: CC2 DMA request disabled.<br>`1`: CC2 DMA request enabled. |
| 9 | `CC1DE` | rw | Capture/Compare 1 DMA request enable.<br>`0`: CC1 DMA request disabled.<br>`1`: CC1 DMA request enabled. |
| 8 | `UDE` | rw | Update DMA request enable.<br>`0`: Update DMA request disabled.<br>`1`: Update DMA request enabled. |
| 7 | Reserved | — | Reserved; preserve the reset value. |
| 6 | `TIE` | rw | Trigger interrupt enable.<br>`0`: Trigger interrupt disabled.<br>`1`: Trigger interrupt enabled. |
| 5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `CC4IE` | rw | Capture/Compare 4 interrupt enable.<br>`0`: CC4 interrupt disabled.<br>`1`: CC4 interrupt enabled. |
| 3 | `CC3IE` | rw | Capture/Compare 3 interrupt enable.<br>`0`: CC3 interrupt disabled.<br>`1`: CC3 interrupt enabled. |
| 2 | `CC2IE` | rw | Capture/Compare 2 interrupt enable.<br>`0`: CC2 interrupt disabled.<br>`1`: CC2 interrupt enabled. |
| 1 | `CC1IE` | rw | Capture/Compare 1 interrupt enable.<br>`0`: CC1 interrupt disabled.<br>`1`: CC1 interrupt enabled. |
| 0 | `UIE` | rw | Update interrupt enable.<br>`0`: Update interrupt disabled.<br>`1`: Update interrupt enabled. |

### TIMx_SR

Offset: `0x10`. Reset: `0x0000`. [RM0490 ch 18.4.5](../../stm32c0-ref-manual.pdf#page=498).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `CC4OF` | rc_w0 | Capture/Compare 4 overcapture flag.<br>Refer to CC1OF description |
| 11 | `CC3OF` | rc_w0 | Capture/Compare 3 overcapture flag.<br>Refer to CC1OF description |
| 10 | `CC2OF` | rc_w0 | Capture/compare 2 overcapture flag.<br>Refer to CC1OF description |
| 9 | `CC1OF` | rc_w0 | Capture/Compare 1 overcapture flag.<br>`0`: No overcapture has been detected.<br>`1`: The counter value has been captured in TIMx_CCR1 register while CC1IF flag was already set<br>This flag is set by hardware only when the corresponding channel is configured in input capture mode. It is cleared by software by writing it to '0'. |
| 8:7 | Reserved | — | Reserved; preserve the reset value. |
| 6 | `TIF` | rc_w0 | Trigger interrupt flag.<br>`0`: No trigger event occurred.<br>`1`: Trigger interrupt pending.<br>This flag is set by hardware on the TRG trigger event (active edge detected on TRGI input when the slave mode controller is enabled in all modes but gated mode. It is set when the counter starts or stops when gated mode is selected. It is cleared by software. |
| 5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `CC4IF` | rc_w0 | Capture/Compare 4 interrupt flag.<br>Same behavior as CC1IF. |
| 3 | `CC3IF` | rc_w0 | Capture/Compare 3 interrupt flag.<br>Same behavior as CC1IF. |
| 2 | `CC2IF` | rc_w0 | Capture/Compare 2 interrupt flag.<br>Same behavior as CC1IF. |
| 1 | `CC1IF` | rc_w0 | Capture/compare 1 interrupt flag.<br>`0`: No compare match / No input capture occurred<br>`1`: A compare match or an input capture occurred If channel CC1 is configured as output: this flag is set when the content of the counter TIMx_CNT matches the content of the TIMx_CCR1 register. When the content of TIMx_CCR1 is greater than the content of TIMx_ARR, the CC1IF bit goes high on the counter overflow (in up-counting and up/down-counting modes) or underflow (in down- counting mode). There are 3 possible options for flag setting in center-aligned mode, refer to the CMS bits in the TIMx_CR1 register for the full description. If channel CC1 is configured as input: this bit is set when counter value has been captured in TIMx_CCR1 register (an edge has been detected on IC1, as per the edge sensitivity defined with the CC1P and CC1NP bits setting, in TIMx_CCER).<br>This flag is set by hardware. It is cleared by software (input capture or output compare mode) or by reading the TIMx_CCR1 register (input capture mode only). |
| 0 | `UIF` | rc_w0 | Update interrupt flag.<br>`0`: No update occurred<br>`1`: Update interrupt pending. set by hardware when the registers are updated: At overflow or underflow and if UDIS=0 in the TIMx_CR1 register. When CNT is reinitialized by software using the UG bit in TIMx_EGR register, if URS=0 and UDIS=0 in the TIMx_CR1 register. When CNT is reinitialized by a trigger event (refer to the synchro control register description), if URS=0 and UDIS=0 in the TIMx_CR1 register.<br>Set by hardware on an update event. It is cleared by software. |

### TIMx_EGR

Offset: `0x14`. Reset: `0x0000`. [RM0490 ch 18.4.6](../../stm32c0-ref-manual.pdf#page=499).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:7 | Reserved | — | Reserved; preserve the reset value. |
| 6 | `TG` | w | Trigger generation.<br>`0`: No action<br>`1`: The TIF flag is set in TIMx_SR register. Related interrupt or DMA transfer can occur if enabled.<br>Set by software in order to generate an event, it is automatically cleared by hardware. |
| 5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `CC4G` | w | Capture/compare 4 generation.<br>Same behavior as CC1G. |
| 3 | `CC3G` | w | Capture/compare 3 generation.<br>Same behavior as CC1G. |
| 2 | `CC2G` | w | Capture/compare 2 generation.<br>Same behavior as CC1G. |
| 1 | `CC1G` | w | Capture/compare 1 generation.<br>`0`: No action<br>`1`: A capture/compare event is generated on channel 1: If channel CC1 is configured as output: CC1IF flag is set, Corresponding interrupt or DMA request is sent if enabled. If channel CC1 is configured as input: The current value of the counter is captured in TIMx_CCR1 register. The CC1IF flag is set, the corresponding interrupt or DMA request is sent if enabled. The CC1OF flag is set if the CC1IF flag was already high.<br>Set by software in order to generate an event, it is automatically cleared by hardware. |
| 0 | `UG` | w | Update generation.<br>`0`: No action<br>`1`: Re-initialize the counter and generates an update of the registers. Note that the prescaler counter is cleared too (anyway the prescaler ratio is not affected). The counter is cleared if the center-aligned mode is selected or if DIR=0 (upcounting), else it takes the auto-reload value (TIMx_ARR) if DIR=1 (downcounting).<br>This bit can be set by software, it is automatically cleared by hardware. |

### TIMx_CCMR1 — input capture

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 18.4.7](../../stm32c0-ref-manual.pdf#page=500).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:12 | `IC2F` | rw | Input capture 2 filter. |
| 11:10 | `IC2PSC` | rw | Input capture 2 prescaler. |
| 9:8 | `CC2S` | rw | Capture/compare 2 selection.<br>`00`: CC2 channel is configured as output.<br>`01`: CC2 channel is configured as input, IC2 is mapped on TI2.<br>`10`: CC2 channel is configured as input, IC2 is mapped on TI1.<br>`11`: CC2 channel is configured as input, IC2 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC2S bits are writable only when the channel is OFF (CC2E = 0 in TIMx_CCER). |
| 7:4 | `IC1F` | rw | Input capture 1 filter.<br>`0000`: No filter, sampling is done at fDTS<br>`0001`: FSAMPLING=fCK_INT, N=2<br>`0010`: FSAMPLING=fCK_INT, N=4<br>`0011`: FSAMPLING=fCK_INT, N=8<br>`0100`: FSAMPLING=fDTS/2, N=6<br>`0101`: FSAMPLING=fDTS/2, N=8<br>`0110`: FSAMPLING=fDTS/4, N=6<br>`0111`: FSAMPLING=fDTS/4, N=8<br>`1000`: FSAMPLING=fDTS/8, N=6<br>`1001`: FSAMPLING=fDTS/8, N=8<br>`1010`: FSAMPLING=fDTS/16, N=5<br>`1011`: FSAMPLING=fDTS/16, N=6<br>`1100`: FSAMPLING=fDTS/16, N=8<br>`1101`: FSAMPLING=fDTS/32, N=5<br>`1110`: FSAMPLING=fDTS/32, N=6<br>`1111`: FSAMPLING=fDTS/32, N=8<br>This bit-field defines the frequency used to sample TI1 input and the length of the digital filter applied to TI1. |
| 3:2 | `IC1PSC` | rw | Input capture 1 prescaler.<br>`00`: No prescaler, capture is done each time an edge is detected on the capture input<br>`01`: Capture is done once every 2 events<br>`10`: Capture is done once every 4 events<br>`11`: Capture is done once every 8 events<br>The prescaler is reset as soon as CC1E=0 (TIMx_CCER register). |
| 1:0 | `CC1S` | rw | Capture/Compare 1 selection.<br>`00`: CC1 channel is configured as output<br>`01`: CC1 channel is configured as input, IC1 is mapped on TI1<br>`10`: CC1 channel is configured as input, IC1 is mapped on TI2<br>`11`: CC1 channel is configured as input, IC1 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC1S bits are writable only when the channel is OFF (CC1E = 0 in TIMx_CCER). |

### TIMx_CCMR1 — output compare

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 18.4.8](../../stm32c0-ref-manual.pdf#page=502).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:25 | Reserved | — | Reserved; preserve the reset value. |
| 24, 14:12 | `OC2M` | rw | Output compare 2 mode.<br>Refer to OC1M description on bits 6:4 |
| 23:17 | Reserved | — | Reserved; preserve the reset value. |
| 16, 6:4 | `OC1M` | rw | Output reference mode (including the noncontiguous high bit):<br>`0000` frozen; `0001` active on match; `0010` inactive on match; `0011` toggle; `0100` forced inactive; `0101` forced active.<br>`0110` PWM1: active while CNT &lt; CCR in up-counting; in down-counting inactive while CNT &gt; CCR. `0111` PWM2 reverses these levels.<br>`1000` retriggerable one-pulse mode 1; `1001` mode 2. A trigger restarts PWM1/PWM2 comparison; the update event restores the waiting level.<br>`1010`, `1011` reserved; `1100` combined PWM1 (OR with paired channel); `1101` combined PWM2 (AND); `1110` asymmetric PWM1; `1111` asymmetric PWM2 (paired reference selected by count direction). |
| 15 | `OC2CE` | rw | Output compare 2 clear enable. |
| 11 | `OC2PE` | rw | Output compare 2 preload enable. |
| 10 | `OC2FE` | rw | Output compare 2 fast enable. |
| 9:8 | `CC2S` | rw | Capture/Compare 2 selection.<br>`00`: CC2 channel is configured as output<br>`01`: CC2 channel is configured as input, IC2 is mapped on TI2<br>`10`: CC2 channel is configured as input, IC2 is mapped on TI1<br>`11`: CC2 channel is configured as input, IC2 is mapped on TRC. This mode is working only if an internal trigger input is selected through the TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC2S bits are writable only when the channel is OFF (CC2E = 0 in TIMx_CCER). |
| 7 | `OC1CE` | rw | Output compare 1 clear enable.<br>`0`: OC1Ref is not affected by the ETRF input<br>`1`: OC1Ref is cleared as soon as a High level is detected on ETRF input |
| 3 | `OC1PE` | rw | Output compare 1 preload enable.<br>`0`: Preload register on TIMx_CCR1 disabled. TIMx_CCR1 can be written at anytime, the new value is taken in account immediately.<br>`1`: Preload register on TIMx_CCR1 enabled. Read/Write operations access the preload register. TIMx_CCR1 preload value is loaded in the active register at each update event. |
| 2 | `OC1FE` | rw | Output compare 1 fast enable.<br>`0`: CC1 behaves normally depending on counter and CCR1 values even when the trigger is ON. The minimum delay to activate CC1 output when an edge occurs on the trigger input is 5 clock cycles.<br>`1`: An active edge on the trigger input acts like a compare match on CC1 output. Then, OC is set to the compare level independently from the result of the comparison. Delay to sample the trigger input and to activate CC1 output is reduced to 3 clock cycles. OCFE acts only if the channel is configured in PWM1 or PWM2 mode.<br>It must be used in one-pulse mode (OPM bit set in TIMx_CR1 register), to have the output pulse starting as soon as possible after the starting trigger. |
| 1:0 | `CC1S` | rw | Capture/Compare 1 selection.<br>`00`: CC1 channel is configured as output.<br>`01`: CC1 channel is configured as input, IC1 is mapped on TI1.<br>`10`: CC1 channel is configured as input, IC1 is mapped on TI2.<br>`11`: CC1 channel is configured as input, IC1 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC1S bits are writable only when the channel is OFF (CC1E = 0 in TIMx_CCER). |

### TIMx_CCMR2 — input capture

Offset: `0x1C`. Reset: `0x0000 0000`. [RM0490 ch 18.4.9](../../stm32c0-ref-manual.pdf#page=504).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:12 | `IC4F` | rw | Input capture 4 filter. |
| 11:10 | `IC4PSC` | rw | Input capture 4 prescaler. |
| 9:8 | `CC4S` | rw | Capture/Compare 4 selection.<br>`00`: CC4 channel is configured as output<br>`01`: CC4 channel is configured as input, IC4 is mapped on TI4<br>`10`: CC4 channel is configured as input, IC4 is mapped on TI3<br>`11`: CC4 channel is configured as input, IC4 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC4S bits are writable only when the channel is OFF (CC4E = 0 in TIMx_CCER). |
| 7:4 | `IC3F` | rw | Input capture 3 filter. |
| 3:2 | `IC3PSC` | rw | Input capture 3 prescaler. |
| 1:0 | `CC3S` | rw | Capture/Compare 3 selection.<br>`00`: CC3 channel is configured as output<br>`01`: CC3 channel is configured as input, IC3 is mapped on TI3<br>`10`: CC3 channel is configured as input, IC3 is mapped on TI4<br>`11`: CC3 channel is configured as input, IC3 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC3S bits are writable only when the channel is OFF (CC3E = 0 in TIMx_CCER). |

### TIMx_CCMR2 — output compare

Offset: `0x1C`. Reset: `0x0000 0000`. [RM0490 ch 18.4.10](../../stm32c0-ref-manual.pdf#page=505).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:25 | Reserved | — | Reserved; preserve the reset value. |
| 24, 14:12 | `OC4M` | rw | Output compare 4 mode.<br>Same behavior as OC1M. (bits 6:4 in TIMx_CCMR1 register) |
| 23:17 | Reserved | — | Reserved; preserve the reset value. |
| 16, 6:4 | `OC3M` | rw | Output compare 3 mode.<br>Same behavior as OC1M. (bits 6:4 in TIMx_CCMR1 register) |
| 15 | `OC4CE` | rw | Output compare 4 clear enable. |
| 11 | `OC4PE` | rw | Output compare 4 preload enable. |
| 10 | `OC4FE` | rw | Output compare 4 fast enable. |
| 9:8 | `CC4S` | rw | Capture/Compare 4 selection.<br>`00`: CC4 channel is configured as output<br>`01`: CC4 channel is configured as input, IC4 is mapped on TI4<br>`10`: CC4 channel is configured as input, IC4 is mapped on TI3<br>`11`: CC4 channel is configured as input, IC4 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC4S bits are writable only when the channel is OFF (CC4E = 0 in TIMx_CCER). |
| 7 | `OC3CE` | rw | Output compare 3 clear enable. |
| 3 | `OC3PE` | rw | Output compare 3 preload enable. |
| 2 | `OC3FE` | rw | Output compare 3 fast enable. |
| 1:0 | `CC3S` | rw | Capture/Compare 3 selection.<br>`00`: CC3 channel is configured as output<br>`01`: CC3 channel is configured as input, IC3 is mapped on TI3<br>`10`: CC3 channel is configured as input, IC3 is mapped on TI4<br>`11`: CC3 channel is configured as input, IC3 is mapped on TRC. This mode is working only if an internal trigger input is selected through TS bit (TIMx_SMCR register)<br>This bit-field defines the direction of the channel (input/output) as well as the used input. CC3S bits are writable only when the channel is OFF (CC3E = 0 in TIMx_CCER). |

### TIMx_CCER

Offset: `0x20`. Reset: `0x0000`. [RM0490 ch 18.4.11](../../stm32c0-ref-manual.pdf#page=506).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15 | `CC4NP` | rw | Capture/Compare 4 output Polarity.<br>Same behavior as CC1NP. |
| 14 | Reserved | — | Reserved; preserve the reset value. |
| 13 | `CC4P` | rw | Capture/Compare 4 output Polarity.<br>Same behavior as CC1P. |
| 12 | `CC4E` | rw | Capture/Compare 4 output enable.<br>Refer to CC1E description |
| 11 | `CC3NP` | rw | Capture/Compare 3 output Polarity.<br>Same behavior as CC1NP. |
| 10 | Reserved | — | Reserved; preserve the reset value. |
| 9 | `CC3P` | rw | Capture/Compare 3 output Polarity.<br>Same behavior as CC1P. |
| 8 | `CC3E` | rw | Capture/Compare 3 output enable.<br>Same behavior as CC1E. |
| 7 | `CC2NP` | rw | Capture/Compare 2 output Polarity.<br>Same behavior as CC1NP. |
| 6 | Reserved | — | Reserved; preserve the reset value. |
| 5 | `CC2P` | rw | Capture/Compare 2 output Polarity.<br>Refer to CC1P description |
| 4 | `CC2E` | rw | Capture/Compare 2 output enable.<br>Same behavior as CC1E. |
| 3 | `CC1NP` | rw | Capture/Compare 1 output Polarity.<br>CC1 channel configured as output: CC1NP must be kept cleared in this case. CC1 channel configured as input: used in conjunction with CC1P to define TI1FP1/TI2FP1 polarity. refer to CC1P description. |
| 2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `CC1P` | rw | Capture/Compare 1 output Polarity.<br>`0`: OC1 active high (output mode) / Edge sensitivity selection (input mode, see below)<br>`1`: OC1 active low (output mode) / Edge sensitivity selection (input mode, see below) When CC1 channel is configured as input, both CC1NP/CC1P bits select the active polarity of TI1FP1 and TI2FP1 for trigger or capture operations. CC1NP=0, CC1P=0: non-inverted/rising edge. The circuit is sensitive to TIxFP1 rising edge (capture or trigger operations in reset, external clock or trigger mode), TIxFP1 is not inverted (trigger operation in gated mode or encoder mode). CC1NP=0, CC1P=1: inverted/falling edge. The circuit is sensitive to TIxFP1 falling edge (capture or trigger operations in reset, external clock or trigger mode), TIxFP1 is inverted (trigger operation in gated mode or encoder mode). CC1NP=1, CC1P=1: non-inverted/both edges. The circuit is sensitive to both TIxFP1 rising and falling edges (capture or trigger operations in reset, external clock or trigger mode), TIxFP1is not inverted (trigger operation in gated mode). This configuration must not be used in encoder mode. CC1NP=1, CC1P=0: This configuration is reserved, it must not be used. |
| 0 | `CC1E` | rw | Capture/Compare 1 output enable.<br>`0`: Capture mode disabled / OC1 is not active<br>`1`: Capture mode enabled / OC1 signal is output on the corresponding output pin |

### TIMx_CNT — UIFREMAP = 0

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 18.4.12](../../stm32c0-ref-manual.pdf#page=507).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on 16-bit TIM3; these upper counter bits apply to TIM2 only. |
| 15:0 | `CNT` | rw | Least significant part of counter value. |

### TIMx_CNT — UIFREMAP = 1

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 18.4.13](../../stm32c0-ref-manual.pdf#page=508).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `UIFCPY` | r | Read-only copy of SR.UIF; writes have no effect. Valid when CR1.UIFREMAP = 1. |
| 30:16 | Reserved | — | Reserved on 16-bit TIM3; these upper counter bits apply to TIM2 only. |
| 15:0 | `CNT` | rw | Least significant part of counter value. |

### TIMx_PSC

Offset: `0x28`. Reset: `0x0000`. [RM0490 ch 18.4.14](../../stm32c0-ref-manual.pdf#page=508).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `PSC` | rw | Prescaler value.<br>The counter clock frequency CK_CNT is equal to fCK_PSC / (PSC[15:0] + 1). PSC contains the value to be loaded in the active prescaler register at each update event (including when the counter is cleared through UG bit of TIMx_EGR register or through trigger controller when configured in "reset mode"). |

### TIMx_ARR

Offset: `0x2C`. Reset: `0xFFFF FFFF`. [RM0490 ch 18.4.15](../../stm32c0-ref-manual.pdf#page=509).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on 16-bit TIM3; these upper counter bits apply to TIM2 only. |
| 15:0 | `ARR` | rw | Low Auto-reload value.<br>Refer to the ch 18.3.1: Time-base unit on page 447 for more details about ARR update and behavior. The counter is blocked while the auto-reload value is null. |

### TIMx_CCR1

Offset: `0x34`. Reset: `0x0000 0000`. [RM0490 ch 18.4.16](../../stm32c0-ref-manual.pdf#page=509).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on 16-bit TIM3; these upper counter bits apply to TIM2 only. |
| 15:0 | `CCR1` | rw | Low Capture/Compare 1 value.<br>If channel CC1 is configured as output: CCR1 is the value to be loaded in the actual capture/compare 1 register (preload value). Else the preload value is copied in the active capture/compare 1 register when an update event occurs. The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signaled on OC1 output. If channel CC1is configured as input: CCR1 is the counter value transferred by the last input capture 1 event (IC1). The TIMx_CCR1 register is read-only and cannot be programmed. |

### TIMx_CCR2

Offset: `0x38`. Reset: `0x0000 0000`. [RM0490 ch 18.4.17](../../stm32c0-ref-manual.pdf#page=509).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on 16-bit TIM3; these upper counter bits apply to TIM2 only. |
| 15:0 | `CCR2` | rw | Low Capture/Compare 2 value.<br>The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signalled on OC2 output. If channel CC2 is configured as input: CCR2 is the counter value transferred by the last input capture 2 event (IC2). The TIMx_CCR2 register is read-only and cannot be programmed. |

### TIMx_CCR3

Offset: `0x3C`. Reset: `0x0000 0000`. [RM0490 ch 18.4.18](../../stm32c0-ref-manual.pdf#page=510).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on 16-bit TIM3; these upper counter bits apply to TIM2 only. |
| 15:0 | `CCR3` | rw | Low Capture/Compare value.<br>The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signalled on OC3 output. If channel CC3is configured as input: CCR3 is the counter value transferred by the last input capture 3 event (IC3). The TIMx_CCR3 register is read-only and cannot be programmed. |

### TIMx_CCR4

Offset: `0x40`. Reset: `0x0000 0000`. [RM0490 ch 18.4.19](../../stm32c0-ref-manual.pdf#page=510).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved on 16-bit TIM3; these upper counter bits apply to TIM2 only. |
| 15:0 | `CCR4` | rw | Low Capture/Compare value.<br>1. if CC4 channel is configured as output (CC4S bits): CCR4 is the value to be loaded in the actual capture/compare 4 register (preload value). The active capture/compare register contains the value to be compared to the counter TIMx_CNT and signalled on OC4 output. 2. if CC4 channel is configured as input (CC4S bits in TIMx_CCMR4 register): CCR4 is the counter value transferred by the last input capture 4 event (IC4). The TIMx_CCR4 register is read-only and cannot be programmed. |

### TIMx_DCR

Offset: `0x48`. Reset: `0x0000`. [RM0490 ch 18.4.20](../../stm32c0-ref-manual.pdf#page=511).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:13 | Reserved | — | Reserved; preserve the reset value. |
| 12:8 | `DBL` | rw | DMA burst length.<br>`00000`: 1 transfer,<br>`00001`: 2 transfers,<br>`00010`: 3 transfers, ..<br>`10001`: 18 transfers.<br>This 5-bit vector defines the number of DMA transfers (the timer recognizes a burst transfer when a read or a write access is done to the TIMx_DMAR address). |
| 7:5 | Reserved | — | Reserved; preserve the reset value. |
| 4:0 | `DBA` | rw | DMA base address.<br>`00000`: TIMx_CR1<br>`00001`: TIMx_CR2<br>`00010`: TIMx_SMCR .. Example: Let us consider the following transfer: DBL = 7 transfers & DBA = TIMx_CR1. In this case the transfer is done to/from 7 registers starting from the TIMx_CR1 address.<br>This 5-bit vector defines the base-address for DMA transfers (when read/write access are done through the TIMx_DMAR address). |

### TIMx_DMAR

Offset: `0x4C`. Reset: `0x0000`. [RM0490 ch 18.4.21](../../stm32c0-ref-manual.pdf#page=512).

<!-- field-table: width=16 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 15:0 | `DMAB` | rw | DMA register for burst accesses.<br>A read or write operation to the DMAR register accesses the register located at the address (TIMx_CR1 address) + (DBA + DMA index) x 4 where TIMx_CR1 address is the address of the control register 1, DBA is the DMA base address configured in TIMx_DCR register, DMA index is automatically controlled by the DMA transfer, and ranges from 0 to DBL (DBL configured in TIMx_DCR). |

### TIM3_AF1

Offset: `0x60`. Reset: `0x0000 0000`. [RM0490 ch 18.4.23](../../stm32c0-ref-manual.pdf#page=512).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:18 | Reserved | — | Reserved; preserve the reset value. |
| 17:14 | `ETRSEL` | rw | ETR source selection.<br>`0000`: ETR legacy mode<br>`Others`: Reserved<br>These bits select the ETR input source. |
| 13:0 | Reserved | — | Reserved; preserve the reset value. |

### TIM3_TISEL

Offset: `0x68`. Reset: `0x0000 0000`. [RM0490 ch 18.4.25](../../stm32c0-ref-manual.pdf#page=513).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:20 | Reserved | — | Reserved; preserve the reset value. |
| 19:16 | `TI3SEL` | rw | TI3[0] to TI3[15] input selection.<br>`0000`: TIM3_CH3 input<br>`Others`: Reserved<br>These bits select the TI3[0] to TI3[15] input source. |
| 15:12 | Reserved | — | Reserved; preserve the reset value. |
| 11:8 | `TI2SEL` | rw | TI2[0] to TI2[15] input selection.<br>`0000`: TIM3_CH2 input<br>`Others`: Reserved<br>These bits select the TI2[0] to TI2[15] input source. |
| 7:4 | Reserved | — | Reserved; preserve the reset value. |
| 3:0 | `TI1SEL` | rw | TI1[0] to TI1[15] input selection.<br>`0000`: TIM3_CH1 input<br>`Others`: Reserved<br>These bits select the TI1[0] to TI1[15] input source. |

[Reference index](../README.md)
