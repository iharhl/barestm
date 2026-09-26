# Memory and bus architecture — quick reference

C011F6 has 32 KiB Flash and 6 KiB SRAM (DS13866 p9). The shared RM table on p47 lists a 12 KiB SRAM boundary: do not use it as the C011 capacity. Other-device memory maps do not apply.

| C011F6 region | Start | Size / end |
|---|---|---|
| Main Flash | `0x08000000` | 32 KiB; last byte `0x08007FFF` |
| SRAM | `0x20000000` | 6 KiB; last byte `0x200017FF` |
| Boot alias | `0x00000000` | Mapping depends on boot configuration |

Addresses and capacities are for C011F6. Last-byte addresses above are derived from those sizes. The shared table on RM page 47 lists 12 KiB SRAM; **use the C011-specific 6 KiB capacity**.

| Peripheral | Base address |
|---|---|
| GPIOA / GPIOB / GPIOC / GPIOF | `0x50000000` / `0x50000400` / `0x50000800` / `0x50001400` |
| RCC / Flash / CRC | `0x40021000` / `0x40022000` / `0x40023000` |
| EXTI / DMA1 / DMAMUX | `0x40021800` / `0x40020000` / `0x40020800` |
| SYSCFG / DBG | `0x40010000` / `0x40015800` |
| ADC / TIM1 / SPI1 | `0x40012400` / `0x40012C00` / `0x40013000` |
| USART1 / USART2 | `0x40013800` / `0x40004400` |
| TIM3 / TIM14 / TIM16 / TIM17 | `0x40000400` / `0x40002000` / `0x40014400` / `0x40014800` |
| PWR / I2C1 | `0x40007000` / `0x40005400` |
| RTC / WWDG / IWDG | `0x40002800` / `0x40002C00` / `0x40003000` |

Peripheral addresses follow RM0490 Table 7.

SYSCFG ITLINE offsets use `0x40010000`, not the start of the ITLINE subrange. Core peripherals use absolute addresses listed in their own guides.

Reference: [RM0490 Rev 6, ch 2](../../stm32c0-ref-manual.pdf#page=43); [DS13866 Rev 5](../../stm32c011f6.pdf#page=9) (local PDFs).

[Reference index](../README.md)
