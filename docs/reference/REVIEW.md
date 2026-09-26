# Source discrepancy tracker

Applies to RM0490 Rev 6, PM0223 Rev 9 and DS13866 Rev 5. Official-source audit:
2026-09-26. Only open questions are tracked here. No on-target results have been
collected.

| Item | Status | Decision / next step |
|---|---|---|
| [ICSR](#scb-source-inconsistencies) | Conflicting core documentation | Retain the ST/architecture layout; clarify the generic guide’s narrower layout if needed. |
| [SysTick calibration](#systick-calibration) | Needs board verification | Read CALIB; configure timing from the known clock. |
| [RTC alarm access](#rtc-alarm-subsecond-access-label) | Needs verification | Test SS bit 2 readback or obtain ST clarification. |
| [Trigger routes](#trigger-routes-absent-from-the-implementation-tables) | Deferred until needed | Avoid undocumented routes; investigate only if a configuration requires one. |

## SCB source inconsistencies

The [ICSR table](topics/scb.md#icsr--interrupt-control-and-state) uses
VECTPENDING[20:12], VECTACTIVE[8:0] and read-only ISRPREEMPT[23]. These agree
with [Arm DDI 0419E, ch B3.2.4, Table B3-6](https://documentation-service.arm.com/static/5f8ff05ef86e16515cdbf826#page=230),
which defines ISRPREEMPT for the Armv6-M Debug Extension. Its presence and the
wider field boundaries are not evidence of an Armv7-M copy-paste error.

The remaining disagreement is with
[Arm DUI 0662A, ch 4.3.3](https://documentation-service.arm.com/static/5f04aadfdbdee951c1cdc957#page=94),
which shows narrower exception fields and reserved bit 23. Retain the ST layout,
corroborated by the architecture manual, rather than replacing it with that generic
layout. Seek C011/core-specific clarification if software needs the disputed
behavior. Reading zero at reset cannot distinguish a reserved bit from an inactive
status bit. PM0223's overlapping reserved range and VECTACTIVE access typo are
already corrected in the topic table.

## SysTick calibration

**Needs board verification.** PM0223 p63 gives CALIB reset `0xC0000000`, whereas
p64 says NOREF = 0 and describes HCLK/8. RM0490 ch 13.2 gives calibration 1000.
These do not establish a consistent device value. Arm DDI 0484C ch 4.2 identifies
CALIB as implementer-configured, so a generic core reset value cannot settle it.
The [SysTick guide](topics/systick.md) uses explicit processor-clock/reload setup.

Read `0xE000E01C` before startup and record NOREF, SKEW and TENMS separately.
A read establishes the encoded value on that silicon; independently measure the
reference-clock countdown if HCLK/8 operation is needed. Do not infer its rate
from the name TENMS or the number 1000 alone.

## RTC alarm subsecond access label

**Needs verification.** RM0490 ch 24.6.14, p673, labels SS bit 2 `w` and the
other SS bits `rw`; its prose describes one comparison field. The
[RTC table](topics/rtc.md) retains the bit-specific caveat. A CMSIS register-wide
read/write qualifier would not prove every bit's readback behavior.

On a test setup with no active alarm consumer, save the RTC/alarm configuration,
disable Alarm A, wait for ALRAWF and unlock writes using the documented sequence.
Write comparison values differing only in bit 2, then read ALRMASSR after each
write; include another SS bit as a control. Restore configuration and protection.
Readback verifies storage access only, not alarm-match behavior. ES0569 ch 2.7
also describes RTC reset/debug limitations; avoid resets and halt-dependent alarm
observations during this test. Obtain ST clarification for a general access-type
correction; record a board result with its silicon revision rather than silently
normalizing the table to `rw`.

## Trigger routes absent from the implementation tables

**Needs ST clarification or functional testing.** RM0490 Tables 50–51 name
DMAMUX input 22 `tim14_trgo`, but TIM14 has no documented TRGO control. Do not
substitute TIM14_OC1 based on another STM32 family's implementation.

TIM3's TS encodings include ITR4–ITR8, but Table 85 maps only ITR0–ITR3.
TIM2/TIM15 routes are unavailable on C011. Keep unmapped inputs out of normal
configurations until their source is established.

Investigation is deferred until a configuration needs one of these routes. At that
point, obtain ST clarification or run an isolated functional test with a known
working trigger as a control, accounting for ES0569 DMAMUX/timer limitations.
Do not assume an undocumented input is disconnected or harmless; lack of a trigger
can stall a transfer, and a failed test alone does not establish that a route is absent.

## Verification record and scope

For board checks, record exact part/package, DBG_IDCODE device/revision, CPUID,
reset method, debugger/reset-halt settings, firmware revision, clock settings,
raw reads, expected behavior and observed behavior. Capture core reset reads
before startup executes; attaching to running firmware is not a reset test.

A minimal debugger read checklist (32-bit reads, after reset halt):

| Register | Address | Purpose |
|---|---|---|
| CPUID | `0xE000ED00` | Identify the actual core revision. |
| STK_CALIB | `0xE000E01C` | Decode NOREF[31], SKEW[30], TENMS[23:0]. |

The [ES0569 Rev 4 errata](https://www.st.com/resource/en/errata_sheet/es0569-stm32c011x4x6-device-errata-stmicroelectronics.pdf)
was checked for these conflicts; it does not settle the remaining field/route
questions. This is not a complete audit of its workarounds against the firmware.
Family/peripheral exclusions and package bonding are ordinary applicability
rules in [device capabilities](topics/device.md) and [pins](topics/pins.md), not
unresolved source discrepancies.
