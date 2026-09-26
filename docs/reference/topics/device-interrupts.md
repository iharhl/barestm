# Device interrupt assignments — quick reference

Family-wide vector table includes absent sources. C011 has no USB, CRS, TIM2, TIM15, I2C2, SPI2, USART3/4, FDCAN or VDDIO2/PVM. DMA has only three channels.

Use the family vector table only after applying the C011 feature filter. Hardware IRQ numbers differ from exception/vector indices.

| IRQ | C011 source |
|---|---|
| 0 | WWDG |
| 2, 3, 4 | RTC, Flash, RCC (no CRS) |
| 5, 6, 7 | EXTI0_1, EXTI2_3, EXTI4_15 |
| 9, 10 | DMA1 channel 1; DMA1 channels 2–3 |
| 11 | DMAMUX |
| 12 | ADC |
| 13, 14 | TIM1 break/update/trigger/commutation; TIM1 capture/compare |
| 16, 19, 21, 22 | TIM3, TIM14, TIM16, TIM17 |
| 23, 25, 27, 28 | I2C1, SPI1, USART1, USART2 |

The filter above combines RM vector assignments with DS13866 device availability. Do not install handlers for absent family peripherals as though they existed. Shared IRQs still require checking and clearing the peripheral source.

Priority programming and exception state are covered by [NVIC](nvic.md) and [exceptions](exceptions.md).

Reference: [RM0490 Rev 6, ch 13](../../stm32c0-ref-manual.pdf#page=259) (local PDFs).

[Reference index](../README.md)
