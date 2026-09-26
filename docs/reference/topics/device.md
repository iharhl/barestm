# C011 device capabilities — quick reference

C011x4/x6 family. Select F6 memory capacity and the actual package/order code; do not assume every listed pin is bonded.

**Target: STM32C011F6 — Cortex-M0+, 32 KiB Flash, 6 KiB SRAM.** The device includes an MPU.

| Area | Implemented C011 resources |
|---|---|
| GPIO | Ports A, B, C, F; bonded pins depend on package/remapping |
| Timers | TIM1, TIM3, TIM14, TIM16, TIM17; IRTIM |
| Data movement | DMA1 with three channels; DMAMUX |
| Serial | USART1, USART2, SPI1/I2S1, I2C1 |
| Analog | ADC, internal temperature sensor and VREFINT |
| System | RCC, Flash, PWR, SYSCFG, EXTI, CRC, RTC, IWDG, WWDG, DBG |
| Core | CPU special registers, NVIC, SCB, SysTick, MPU |

**Absent:** CRS, HSIUSB48, USB, FDCAN, TIM2, TIM15, SPI2, I2C2, USART3/4, VDDIO2. Port D is absent from the C011 block diagram. Do not use corresponding family-wide register fields or interrupt sources.

A register address in the family manual does not establish that the device implements it. Likewise, a port bit or AF entry does not prove that the signal is bonded on your package.

See [pins](pins.md), [memory](memory.md), and [source discrepancies](../REVIEW.md).

## Timers

All five peripheral timers have 16-bit counters. SysTick is a separate core timer.

| Timer | Counting modes | Capture/compare channels | DMA requests | Distinctive features |
|---|---|---|---|---|
| TIM1 | Up, down, center-aligned | 4 external + 2 internal | Yes | Complementary outputs, break input, dead time |
| TIM3 | Up, down, center-aligned | 4 | Yes | General-purpose capture/compare and PWM |
| TIM14 | Up | 1 | No | Small timebase or single-channel capture/compare |
| TIM16 / TIM17 | Up | 1 each | Yes | Complementary output and break/dead-time controls |

Source: DS13866 Table 7, p21. Compare this table before transferring a setup between timers.

Reference: [DS13866 Rev 5, ch 2–3](../../stm32c011f6.pdf#page=9); [RM0490 Rev 6](../../stm32c0-ref-manual.pdf#page=42) (local PDFs).

[Reference index](../README.md)
