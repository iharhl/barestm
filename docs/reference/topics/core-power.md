# Core sleep and wakeup — quick reference

Use ch 2.5 for sleep entry, wake conditions, event state and programming hints. WFI and WFE have different wake/event semantics.

SCB SCR controls core sleep behavior; STM32 PWR and RCC determine the device power mode and clocks. Pair this guide with [PWR](pwr.md), [RCC](rcc.md) and the chosen wake source.

Read the WFE/WFI instruction restrictions in ch 3.7.11–3.7.12 before relying on pending events or interrupt masks.

Reference: [PM0223 Rev 9, ch 2.5](../../stm32-cortexm0-mcus-programming-manual.pdf#page=21) (local PDFs).

[Reference index](../README.md)
