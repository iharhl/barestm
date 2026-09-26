# RTC — register reference

Base: `0x40002800`. Read write protection, initialization mode, synchronization and calendar format rules before setting time or alarms.

Lookup groups: calendar/prescalers; control/status; alarm/subsecond; write-protection; timestamp; calibration; flag clearing. Preserve the source conditions for reading a consistent calendar value.

RTC clock selection belongs to [RCC](rcc.md); alarm/wakeup routing also involves [EXTI](exti.md) and [PWR](pwr.md).

Unlock protected registers by writing WPR keys `0xCA`, then `0x53`; any other key
re-enables protection. Calendar writes require INIT = 1 and INITF = 1. With shadow
registers enabled, read SSR (if needed), then TR, then DR to release the snapshot lock.

Each table follows one register layout. Alternate layouts remain separate.
Types and reserved-bit rules are defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [RTC_TR](#rtc_tr) | Read or set the BCD time of day. | ch 24.6.1 |
| [RTC_DR](#rtc_dr) | Read or set the BCD calendar date and weekday. | ch 24.6.2 |
| [RTC_SSR](#rtc_ssr) | Read the subsecond counter. | ch 24.6.3 |
| [RTC_ICSR](#rtc_icsr) | Enter initialization mode and check synchronization/write readiness. | ch 24.6.4 |
| [RTC_PRER](#rtc_prer) | Set the asynchronous and synchronous calendar prescalers. | ch 24.6.5 |
| [RTC_CR](#rtc_cr) | Configure time format, alarm, timestamp and output behavior. | ch 24.6.6 |
| [RTC_WPR](#rtc_wpr) | Unlock or protect RTC register writes. | ch 24.6.7 |
| [RTC_CALR](#rtc_calr) | Adjust clock accuracy through smooth calibration. | ch 24.6.8 |
| [RTC_SHIFTR](#rtc_shiftr) | Apply a fractional-second/time adjustment. | ch 24.6.9 |
| [RTC_TSTR](#rtc_tstr) | Read the captured timestamp time. | ch 24.6.10 |
| [RTC_TSDR](#rtc_tsdr) | Read the captured timestamp date. | ch 24.6.11 |
| [RTC_TSSSR](#rtc_tsssr) | Read the captured timestamp subsecond value. | ch 24.6.12 |
| [RTC_ALRMAR](#rtc_alrmar) | Set alarm A's calendar match and masks. | ch 24.6.13 |
| [RTC_ALRMASSR](#rtc_alrmassr) | Set alarm A's subsecond match and mask. | ch 24.6.14 |
| [RTC_SR](#rtc_sr) | Read raw alarm and timestamp flags. | ch 24.6.15 |
| [RTC_MISR](#rtc_misr) | Read enabled alarm and timestamp interrupt status. | ch 24.6.16 |
| [RTC_SCR](#rtc_scr) | Clear alarm and timestamp flags. | ch 24.6.17 |

## Registers

### RTC_TR

Offset: `0x00`. Reset: `0x0000 0000`. [RM0490 ch 24.6.1](../../stm32c0-ref-manual.pdf#page=661).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:23 | Reserved | — | Reserved; preserve the reset value. |
| 22 | `PM` | rw | AM/PM notation.<br>`0`: AM or 24-hour format<br>`1`: PM |
| 21:20 | `HT` | rw | Hour tens in BCD format. |
| 19:16 | `HU` | rw | Hour units in BCD format. |
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14:12 | `MNT` | rw | Minute tens in BCD format. |
| 11:8 | `MNU` | rw | Minute units in BCD format. |
| 7 | Reserved | — | Reserved; preserve the reset value. |
| 6:4 | `ST` | rw | Second tens in BCD format. |
| 3:0 | `SU` | rw | Second units in BCD format. |

Writes require the RTC write-protection unlock sequence. Write only in initialization mode.

### RTC_DR

Offset: `0x04`. Reset: `0x0000 2101`. [RM0490 ch 24.6.2](../../stm32c0-ref-manual.pdf#page=662).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:20 | `YT` | rw | Year tens in BCD format. |
| 19:16 | `YU` | rw | Year units in BCD format. |
| 15:13 | `WDU` | rw | Week day units.<br>`000`: Forbidden<br>`001`: Monday ..<br>`111`: Sunday |
| 12 | `MT` | rw | Month tens in BCD format. |
| 11:8 | `MU` | rw | Month units in BCD format. |
| 7:6 | Reserved | — | Reserved; preserve the reset value. |
| 5:4 | `DT` | rw | Date tens in BCD format. |
| 3:0 | `DU` | rw | Date units in BCD format. |

Writes require the RTC write-protection unlock sequence. Write only in initialization mode.

### RTC_SSR

Offset: `0x08`. Reset: `0x0000 0000`. [RM0490 ch 24.6.3](../../stm32c0-ref-manual.pdf#page=663).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `SS` | r | Sub second value.<br>SS[15:0] is the value in the synchronous prescaler counter. The fraction of a second is given by the formula below: Second fraction = (PREDIV_S - SS) / (PREDIV_S + 1) SS can be larger than PREDIV_S only after a shift operation. |

### RTC_ICSR

Offset: `0x0C`. Reset: `0x0000 0007`. [RM0490 ch 24.6.4](../../stm32c0-ref-manual.pdf#page=663).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | `RECALPF` | r | Recalibration pending Flag.<br>The RECALPF status flag is automatically set to 1 when software writes to the RTC_CALR register, indicating that the RTC_CALR register is blocked. When the new calibration settings are taken into account, this bit returns to 0. Refer to Re-calibration on-the-fly. |
| 15:8 | Reserved | — | Reserved; preserve the reset value. |
| 7 | `INIT` | rw | Initialization mode.<br>`0`: Free running mode<br>`1`: Initialization mode used to program time and date register (RTC_TR and RTC_DR), and prescaler register (RTC_PRER). Counters are stopped and start counting from the new value when INIT is reset. |
| 6 | `INITF` | r | Initialization flag.<br>`0`: Calendar registers update is not allowed<br>`1`: Calendar registers update is allowed<br>When this bit is set to 1, the RTC is in initialization state, and the time, date and prescaler registers can be updated. |
| 5 | `RSF` | rc_w0 | Registers synchronization flag.<br>`0`: Calendar shadow registers not yet synchronized<br>`1`: Calendar shadow registers synchronized<br>Set by hardware each time the calendar registers are copied into the shadow registers (RTC_SSR, RTC_TR and RTC_DR). Cleared by hardware in initialization mode, while a shift operation is pending (SHPF = 1), or when in bypass shadow register mode (BYPSHAD = 1). This bit can also be cleared by software. It is cleared either by software or by hardware in initialization mode. |
| 4 | `INITS` | r | Initialization status flag.<br>`0`: Calendar has not been initialized<br>`1`: Calendar has been initialized<br>Set by hardware when the calendar year field is different from 0 (Power-on reset state). |
| 3 | `SHPF` | r | Shift operation pending.<br>`0`: No shift operation is pending<br>`1`: A shift operation is pending<br>This flag is set by hardware as soon as a shift operation is initiated by a write to the RTC_SHIFTR register. It is cleared by hardware when the corresponding shift operation has been executed. |
| 2:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `ALRAWF` | r | Alarm A write flag.<br>`0`: Alarm A update not allowed<br>`1`: Alarm A update allowed<br>Set by hardware when alarm A values can be changed, after the ALRAE bit has been set to 0 in RTC_CR. It is cleared by hardware in initialization mode. |

Writes require the RTC write-protection unlock sequence.

### RTC_PRER

Offset: `0x10`. Reset: `0x007F 00FF`. [RM0490 ch 24.6.5](../../stm32c0-ref-manual.pdf#page=665).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:23 | Reserved | — | Reserved; preserve the reset value. |
| 22:16 | `PREDIV_A` | rw | Asynchronous prescaler factor.<br>This is the asynchronous division factor: ck_apre frequency = RTCCLK frequency/(PREDIV_A+1) |
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14:0 | `PREDIV_S` | rw | Synchronous prescaler factor.<br>This is the synchronous division factor: ck_spre frequency = ck_apre frequency/(PREDIV_S+1) |

Writes require the RTC write-protection unlock sequence. Write only in initialization mode.

### RTC_CR

Offset: `0x18`. Reset: `0x0000 0000`. [RM0490 ch 24.6.6](../../stm32c0-ref-manual.pdf#page=665).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `OUT2EN` | rw | RTC_OUT2 output enable.<br>Setting this bit allows to remap the RTC outputs on RTC_OUT2 as follows: OUT2EN = 0: RTC output 2 disable If OSEL ≠ 00 or TAMPOE = 1: TAMPALRM is output on RTC_OUT1 If OSEL = 00 and TAMPOE = 0 and COE = 1: CALIB is output on RTC_OUT1 OUT2EN = 1: RTC output 2 enable If (OSEL ≠ 00 or TAMPOE = 1) and COE = 0: TAMPALRM is output on RTC_OUT2 If OSEL = 00 and TAMPOE = 0 and COE = 1: CALIB is output on RTC_OUT2 If (OSEL≠ 00 or TAMPOE = 1) and COE = 1: CALIB is output on RTC_OUT2 and TAMPALRM is output on RTC_OUT1. |
| 30 | `TAMPALRM_TYPE` | rw | TAMPALRM output type.<br>`0`: TAMPALRM is push-pull output<br>`1`: TAMPALRM is open-drain output |
| 29 | `TAMPALRM_PU` | rw | TAMPALRM pull-up enable.<br>`0`: No pull-up is applied on TAMPALRM output<br>`1`: A pull-up is applied on TAMPALRM output |
| 28:24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | `COE` | rw | Calibration output enable.<br>`0`: Calibration output disabled<br>`1`: Calibration output enabled<br>This bit enables the CALIB output |
| 22:21 | `OSEL` | rw | Output selection.<br>`00`: Output disabled<br>`01`: Alarm A output enabled<br>`10`: Reserved<br>`11`: Reserved<br>Select the flag to be routed to TAMPALRM output. |
| 20 | `POL` | rw | Output polarity.<br>`0`: The pin is high when ALRAF is asserted (depending on OSEL[1:0]).<br>`1`: The pin is low when ALRAF is asserted (depending on OSEL[1:0]).<br>Configure the polarity of TAMPALRM output. |
| 19 | `COSEL` | rw | Calibration output selection.<br>`0`: Calibration output is 512 Hz<br>`1`: Calibration output is 1 Hz These frequencies are valid for RTCCLK at 32.768 kHz and prescalers at their default values (PREDIV_A = 127 and PREDIV_S = 255). Refer to ch 24.3.14: Calibration clock output.<br>When COE = 1, this bit selects which signal is output on CALIB. |
| 18 | `BKP` | rw | Backup.<br>This bit can be written by the user to memorize whether the daylight saving time change has been performed or not. |
| 17 | `SUB1H` | w | Subtract 1 hour (winter time change).<br>`0`: No effect<br>`1`: Subtracts 1 hour to the current time. This can be used for winter time change.<br>When this bit is set outside initialization mode, 1 hour is subtracted to the calendar time if the current hour is not 0. Always read as 0. Setting this bit has no effect when current hour is 0. |
| 16 | `ADD1H` | w | Add 1 hour (summer time change).<br>`0`: No effect<br>`1`: Adds 1 hour to the current time. This can be used for summer time change<br>When this bit is set outside initialization mode, 1 hour is added to the calendar time. Always read as 0. |
| 15 | `TSIE` | rw | Timestamp interrupt enable.<br>`0`: Timestamp interrupt disable<br>`1`: Timestamp interrupt enable |
| 14:13 | Reserved | — | Reserved; preserve the reset value. |
| 12 | `ALRAIE` | rw | Alarm A interrupt enable.<br>`0`: Alarm A interrupt disabled<br>`1`: Alarm A interrupt enabled |
| 11 | `TSE` | rw | Timestamp enable.<br>`0`: Timestamp disable<br>`1`: Timestamp enable |
| 10:9 | Reserved | — | Reserved; preserve the reset value. |
| 8 | `ALRAE` | rw | Alarm A enable.<br>`0`: Alarm A disabled<br>`1`: Alarm A enabled |
| 7 | Reserved | — | Reserved; preserve the reset value. |
| 6 | `FMT` | rw | Hour format.<br>`0`: 24 hour/day format<br>`1`: AM/PM hour format |
| 5 | `BYPSHAD` | rw | Bypass the shadow registers.<br>`0`: Calendar values (when reading from RTC_SSR, RTC_TR, and RTC_DR) are taken from the shadow registers, which are updated once every two RTCCLK cycles.<br>`1`: Calendar values (when reading from RTC_SSR, RTC_TR, and RTC_DR) are taken directly from the calendar counters.<br>If the frequency of the APB1 clock is less than seven times the frequency of RTCCLK, BYPSHAD must be set to 1. |
| 4 | `REFCKON` | rw | RTC_REFIN reference clock detection enable (50 or 60 Hz).<br>`0`: RTC_REFIN detection disabled<br>`1`: RTC_REFIN detection enabled<br>PREDIV_S must be 0x00FF. |
| 3 | `TSEDGE` | rw | Timestamp event active edge.<br>`0`: RTC_TS input rising edge generates a timestamp event<br>`1`: RTC_TS input falling edge generates a timestamp event TSE must be reset when TSEDGE is changed to avoid unwanted TSF setting. |
| 2:0 | Reserved | — | Reserved; preserve the reset value. |

Writes require the RTC write-protection unlock sequence.

### RTC_WPR

Offset: `0x24`. Reset: `0x0000 0000`. [RM0490 ch 24.6.7](../../stm32c0-ref-manual.pdf#page=668).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | Reserved | — | Reserved; preserve the reset value. |
| 7:0 | `KEY` | w | Write protection key.<br>This byte is written by software. Refer to RTC register write protection for a description of how to unlock RTC register write protection. |

### RTC_CALR

Offset: `0x28`. Reset: `0x0000 0000`. [RM0490 ch 24.6.8](../../stm32c0-ref-manual.pdf#page=668).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15 | `CALP` | rw | Increase frequency of RTC by 488.5 ppm.<br>`0`: No RTCCLK pulses are added.<br>`1`: One RTCCLK pulse is effectively inserted every 211 pulses (frequency increased by 488.5 ppm). This feature is intended to be used in conjunction with CALM, which lowers the frequency of the calendar with a fine resolution. if the input frequency is 32768 Hz, the number of RTCCLK pulses added during a 32-second window is calculated as follows: (512 × CALP) - CALM. Refer to ch 24.3.12: RTC smooth digital calibration. |
| 14 | `CALW8` | rw | Use an 8-second calibration cycle period.<br>When CALW8 is set to 1, the 8-second calibration cycle period is selected. CALM[1:0] are stuck at 00 when CALW8 = 1. |
| 13 | `CALW16` | rw | Use a 16-second calibration cycle period.<br>When CALW16 is set to 1, the 16-second calibration cycle period is selected. This bit must not be set to 1 if CALW8 = 1. CALM[0] is stuck at 0 when CALW16 = 1. |
| 12:9 | Reserved | — | Reserved; preserve the reset value. |
| 8:0 | `CALM` | rw | Calibration minus.<br>This decreases the frequency of the calendar with a resolution of 0.9537 ppm. |

Writes require the RTC write-protection unlock sequence.

### RTC_SHIFTR

Offset: `0x2C`. Reset: `0x0000 0000`. [RM0490 ch 24.6.9](../../stm32c0-ref-manual.pdf#page=669).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `ADD1S` | w | Add one second.<br>`0`: No effect<br>`1`: Add one second to the clock/calendar write only and is always read as zero. Writing to this bit has no effect when a shift operation is pending (when SHPF = 1, in RTC_ICSR). This function is intended to be used with SUBFS (see description below) in order to effectively add a fraction of a second to the clock in an atomic operation. |
| 30:15 | Reserved | — | Reserved; preserve the reset value. |
| 14:0 | `SUBFS` | w | Subtract a fraction of a second.<br>Write only and is always read as zero. Writing to this bit has no effect when a shift operation is pending (when SHPF = 1, in RTC_ICSR). The value which is written to SUBFS is added to the synchronous prescaler counter. Since this counter counts down, this operation effectively subtracts from (delays) the clock by: Delay (seconds) = SUBFS / (PREDIV_S + 1) A fraction of a second can effectively be added to the clock (advancing the clock) when the ADD1S function is used in conjunction with SUBFS, effectively advancing the clock by: Advance (seconds) = (1 - (SUBFS / (PREDIV_S + 1))). Writing to SUBFS causes RSF to be cleared. Software can then wait until RSF = 1 to be sure that the shadow registers have been updated with the shifted time. |

Writes require the RTC write-protection unlock sequence.

### RTC_TSTR

Offset: `0x30`. Reset: `0x0000 0000`. [RM0490 ch 24.6.10](../../stm32c0-ref-manual.pdf#page=670).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:23 | Reserved | — | Reserved; preserve the reset value. |
| 22 | `PM` | r | AM/PM notation.<br>`0`: AM or 24-hour format<br>`1`: PM |
| 21:20 | `HT` | r | Hour tens in BCD format. |
| 19:16 | `HU` | r | Hour units in BCD format. |
| 15 | Reserved | — | Reserved; preserve the reset value. |
| 14:12 | `MNT` | r | Minute tens in BCD format. |
| 11:8 | `MNU` | r | Minute units in BCD format. |
| 7 | Reserved | — | Reserved; preserve the reset value. |
| 6:4 | `ST` | r | Second tens in BCD format. |
| 3:0 | `SU` | r | Second units in BCD format. |

### RTC_TSDR

Offset: `0x34`. Reset: `0x0000 0000`. [RM0490 ch 24.6.11](../../stm32c0-ref-manual.pdf#page=671).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:13 | `WDU` | r | Week day units. |
| 12 | `MT` | r | Month tens in BCD format. |
| 11:8 | `MU` | r | Month units in BCD format. |
| 7:6 | Reserved | — | Reserved; preserve the reset value. |
| 5:4 | `DT` | r | Date tens in BCD format. |
| 3:0 | `DU` | r | Date units in BCD format. |

### RTC_TSSSR

Offset: `0x38`. Reset: `0x0000 0000`. [RM0490 ch 24.6.12](../../stm32c0-ref-manual.pdf#page=671).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | Reserved | — | Reserved; preserve the reset value. |
| 15:0 | `SS` | r | Sub second value.<br>SS[15:0] is the value of the synchronous prescaler counter when the timestamp event occurred. |

### RTC_ALRMAR

Offset: `0x40`. Reset: `0x0000 0000`. [RM0490 ch 24.6.13](../../stm32c0-ref-manual.pdf#page=672).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `MSK4` | rw | Alarm A date mask.<br>`0`: Alarm A set if the date/day match<br>`1`: Date/day don't care in alarm A comparison |
| 30 | `WDSEL` | rw | Week day selection.<br>`0`: DU[3:0] represents the date units<br>`1`: DU[3:0] represents the week day. DT[1:0] is don't care. |
| 29:28 | `DT` | rw | Date tens in BCD format. |
| 27:24 | `DU` | rw | Date units or day in BCD format. |
| 23 | `MSK3` | rw | Alarm A hours mask.<br>`0`: Alarm A set if the hours match<br>`1`: Hours don't care in alarm A comparison |
| 22 | `PM` | rw | AM/PM notation.<br>`0`: AM or 24-hour format<br>`1`: PM |
| 21:20 | `HT` | rw | Hour tens in BCD format. |
| 19:16 | `HU` | rw | Hour units in BCD format. |
| 15 | `MSK2` | rw | Alarm A minutes mask.<br>`0`: Alarm A set if the minutes match<br>`1`: Minutes don't care in alarm A comparison |
| 14:12 | `MNT` | rw | Minute tens in BCD format. |
| 11:8 | `MNU` | rw | Minute units in BCD format. |
| 7 | `MSK1` | rw | Alarm A seconds mask.<br>`0`: Alarm A set if the seconds match<br>`1`: Seconds don't care in alarm A comparison |
| 6:4 | `ST` | rw | Second tens in BCD format. |
| 3:0 | `SU` | rw | Second units in BCD format. |

Writes require the RTC write-protection unlock sequence. Write only with ICSR.ALRAWF = 1 or in initialization mode.

### RTC_ALRMASSR

Offset: `0x44`. Reset: `0x0000 0000`. [RM0490 ch 24.6.14](../../stm32c0-ref-manual.pdf#page=673).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:28 | Reserved | — | Reserved; preserve the reset value. |
| 27:24 | `MASKSS` | rw | Number of low subsecond bits to compare: 0 disables subsecond comparison (alarm checked when seconds increment); values 1–15 compare SS[value−1:0] and ignore higher bits. Value 15 compares all SS[14:0]. Counter overflow bit 15 is never compared. |
| 23:15 | Reserved | — | Reserved; preserve the reset value. |
| 14:0 | `SS` | rw/w | Alarm subsecond comparison value. MASKSS selects how many low bits participate. Write only with ALRAWF = 1 or in initialization mode. The source diagram labels bit 2 w and bits 14:3/1:0 rw; do not rely on bit 2 readback without checking the discrepancy in [source review](../REVIEW.md). |

Writes require the RTC write-protection unlock sequence. Write only with ICSR.ALRAWF = 1 or in initialization mode.

### RTC_SR

Offset: `0x50`. Reset: `0x0000 0000`. [RM0490 ch 24.6.15](../../stm32c0-ref-manual.pdf#page=673).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `TSOVF` | r | Timestamp overflow flag.<br>This flag is set by hardware when a timestamp event occurs while TSF is already set. It is recommended to check and then clear TSOVF only after clearing the TSF bit. Otherwise, an overflow might not be noticed if a timestamp event occurs immediately before the TSF bit is cleared. |
| 3 | `TSF` | r | Timestamp flag.<br>This flag is set by hardware when a timestamp event occurs. |
| 2:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `ALRAF` | r | Alarm A flag.<br>This flag is set by hardware when the time/date registers (RTC_TR and RTC_DR) match the alarm A register (RTC_ALRMAR). The bits of this register are cleared few APB clock cycles after setting their corresponding clear bit in the RTC_SCR register. After clearing the flag, read it until it is read at 0 before leaving the interrupt routine. |

### RTC_MISR

Offset: `0x54`. Reset: `0x0000 0000`. [RM0490 ch 24.6.16](../../stm32c0-ref-manual.pdf#page=674).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `TSOVMF` | r | Timestamp overflow masked flag.<br>This flag is set by hardware when a timestamp interrupt occurs while TSMF is already set. It is recommended to check and then clear TSOVF only after clearing the TSF bit. Otherwise, an overflow might not be noticed if a timestamp event occurs immediately before the TSF bit is cleared. |
| 3 | `TSMF` | r | Timestamp masked flag.<br>This flag is set by hardware when a timestamp interrupt occurs. |
| 2:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `ALRAMF` | r | Alarm A masked flag.<br>This flag is set by hardware when the alarm A interrupt occurs. The bits of this register are cleared few APB clock cycles after setting their corresponding clear bit in the RTC_SCR register. After clearing the flag, read it until it is read at 0 before leaving the interrupt routine. |

### RTC_SCR

Offset: `0x5C`. Reset: `0x0000 0000`. [RM0490 ch 24.6.17](../../stm32c0-ref-manual.pdf#page=675).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `CTSOVF` | w | Clear timestamp overflow flag.<br>Writing 1 in this bit clears the TSOVF bit in the RTC_SR register. It is recommended to check and then clear TSOVF only after clearing the TSF bit. Otherwise, an overflow might not be noticed if a timestamp event occurs immediately before the TSF bit is cleared. |
| 3 | `CTSF` | w | Clear timestamp flag.<br>Writing 1 in this bit clears the TSOVF bit in the RTC_SR register. |
| 2:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `CALRAF` | w | Clear alarm A flag.<br>Writing 1 in this bit clears the ALRAF bit in the RTC_SR register. |

[Reference index](../README.md)
