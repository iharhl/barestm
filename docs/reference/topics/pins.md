# Package pins and alternate functions — quick reference

C011x4/x6 family. Select F6 memory capacity and the actual package/order code; do not assume every listed pin is bonded.

Choose the actual package/order code before using pin numbers. Not every signal is bonded on every package.

| Common signal | Port | AF |
|---|---|---|
| USART1_TX | PA0 | AF4 |
| USART1_RX | PA1 | AF4 |
| SWDIO | PA13 | AF0 |
| SWCLK | PA14 | AF0 |

The mappings above use DS13866 Table 13.

Full mappings: Port A AF0–7 on p31; Port A AF8–15 and Port B/C on p32; Port F on p33.

PA9/PA10 can replace PA11/PA12 through SYSCFG remapping. PA13/PA14 have debug-related reset configuration. Preserve table footnotes and distinguish port names, package pin numbers, AF numbers and ADC channel numbers.

Reference: [DS13866 Rev 5, ch 4](../../stm32c011f6.pdf#page=27) (local PDFs).

[Reference index](../README.md)
