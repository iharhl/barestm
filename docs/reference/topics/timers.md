# Peripheral timer setup and behavior

Use the complete register tables for [TIM1](tim1.md), [TIM3](tim3.md),
[TIM14](tim14.md) and [TIM16/17](tim16-17.md). The
[device comparison](device.md#timers) lists supported modes and channels.
TIM2 is absent on C011; all implemented peripheral counters are 16-bit.

## Clock, prescaler and period

Derive the timer input clock from RCC first. It is PCLK when the APB prescaler
is 1, and twice PCLK otherwise. PSC divides that timer input by `PSC + 1`.
CKD controls the filter/dead-time clock, not the counter prescaler.

For a simple up-counter, the period is `(PSC + 1) × (ARR + 1) / timer_clock`.
An ARR value of zero blocks counting. This formula does not directly describe
center-aligned operation, external clocking or an advanced timer's repetition counter.

## Buffered changes and update events

PSC is buffered: writing it does not immediately change the active divider.
ARPE enables buffering for ARR, and each OCxPE enables buffering for its CCRx.
An update event transfers those buffered values into the active registers.
Writing EGR.UG requests an update and reinitializes the counter/prescaler.

UDIS suppresses update events. URS restricts which update sources generate
interrupt/DMA requests; it does not make UG equivalent to an ordinary register
write. Check UIF after an initialization update so the first enabled interrupt
is not an accidental leftover from setup.

For a basic periodic interrupt, configure PSC/ARR, issue UG to load the buffered
settings, acknowledge UIF, enable DIER.UIE and the NVIC IRQ, then enable CEN.
SR flags use write-zero-to-clear semantics. Avoid a read-modify-write that could
clear another flag raised between the read and write.

## Capture, compare and PWM

CCMR input-capture and output-compare layouts describe the same addresses but
have different fields. Select the direction with CCxS while the channel is off,
then use the corresponding table on the instance page. Some mode fields have
a noncontiguous high bit; the complete tables show both positions.

In up-counting PWM1, the internal reference is active while `CNT < CCRx`;
PWM2 reverses that condition. CCxP controls output polarity, and CCxE enables
the channel output. TIM1 and TIM16/17 also need BDTR.MOE. Break, off-state,
complementary-output and dead-time controls can override the pin state.

Reference: [RM0490 Rev 6, ch 17–20](../../stm32c0-ref-manual.pdf#page=345).

[Reference index](../README.md)
