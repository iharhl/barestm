# Exceptions and faults — quick reference

Read ch 2.3 for pending/active states, vector selection, priorities, entry/return and tail chaining; ch 2.4 covers faults and lockup.

The basic exception frame contains R0–R3, R12, LR, PC and xPSR. EXC_RETURN describes the return context and stack choice; it is not an ordinary code address. Preserve alignment and the valid Thumb state.

Core exception priorities and peripheral IRQ numbers are different concepts. See [NVIC](nvic.md), [SCB](scb.md), and [device IRQ assignments](device-interrupts.md).

Reference: [PM0223 Rev 9, ch 2.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=15) (local PDFs).

[Reference index](../README.md)
