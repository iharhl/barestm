# Known discrepancies

These notes apply to RM0490 Rev 6, PM0223 Rev 9 and DS13866 Rev 5.

## C011 SRAM

The C011F6 has **6 KiB SRAM**. RM0490's shared C011/C031 table on p47 displays
12 KiB, but its device-specific table on p51 and DS13866 p9 both specify 6 KiB.
Use the [memory map](topics/memory.md) for C011F6.

## SysTick calibration

PM0223 p63 lists `STK_CALIB` reset as `0xC0000000`, with NOREF set. Its p64 prose
says NOREF reads zero and describes HCLK/8 as a reference clock. RM0490 ch 13.2
separately gives calibration value 1000. These statements do not establish a
consistent reset value. The [SysTick guide](topics/systick.md) uses explicit
processor-clock/reload configuration rather than assuming a calibration value.

The PM address map also lists the SysTick range both as reserved and as the system
timer. Use the dedicated SysTick register addresses on p63. `STK_*` and `SYST_*`
refer to the same timer in these documents.

## Flash prefetch bit

During the initial documentation review, the device header defined
`FLASH_ACR_PRFTEN` as `(1U << 3)`. RM0490 ch 4.7.1 places it at **bit 8** and
reserves bits 7:3. The [Flash guide](topics/flash.md) follows the manual; no firmware
fix was included in this documentation work.

## Family and package scope

The C0 manual describes peripherals and fields absent from C011. Check the
[device capabilities](topics/device.md), especially timer instances, DMA channel
count and serial peripherals. Pin/AF availability also depends on package and
remapping. These notes do not incorporate separate silicon errata or on-target
measurements.

## SCB source inconsistencies

PM0223 ch 4.3.3, pp58–59: the ICSR diagram reserves bit 21 and shows VECTPENDING
at 20:12, but the table also labels 21:9 reserved, overlapping that field. The
reference uses bit 21 as reserved. VECTACTIVE is `r` in the field table but `rw`
in the drawing; the Markdown follows its read-only status behavior.

PM0223 ch 4.3.7, p61: CCR is described as read-only, with STKALIGN at bit 9 and
UNALIGN_TRP at bit 3 both fixed at 1. Its drawing includes unrelated writable
fields, and the summary reset `0x00000204` conflicts with those positions. The
Markdown follows the field prose and leaves the reset value explicitly unresolved.

## MPU region size

PM0223 ch 4.5.4 mentions a 32-byte region example, while ch 4.5.5, pp69–70,
specifies a minimum SIZE of 7 (256 bytes). The reference follows the explicit
SIZE definition and labels the conflict; it does not infer support for smaller
regions from the example.

## RTC alarm subsecond access label

RM0490 ch 24.6.14, p673, labels SS bit 2 `w` and the other SS bits `rw` in its
diagram. The prose treats SS[14:0] as one alarm comparison value and does not
explain a different bit-2 read behavior. The field table retains `rw/w` with the
bit-specific labels; do not treat a normalized `rw` label as verified readback.

## Trigger routes absent from the implementation tables

RM0490 Tables 50–51 name DMAMUX input 22 `tim14_trgo`, but the TIM14 chapter does
not document a TRGO selection/control. The field descriptions show that route as
unresolved rather than silently substituting TIM14_OC1.

TIM3's TS description names ITR4–ITR8, while Table 85 provides connections only
for ITR0–ITR3. The reference retains those field encodings but does not invent
routes for the unmapped inputs. TIM2/TIM15 routes are unavailable on C011.
