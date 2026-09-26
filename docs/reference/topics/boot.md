# Boot modes — quick reference

Read boot configuration together with option bytes, physical remapping, and the empty-Flash check. The address-zero alias and physical Flash address are separate concepts.

Lookup order: ch 3.1 boot selection → ch 3.1.1 physical remap → ch 3.1.3 forced main-Flash boot → ch 3.1.4 empty check. For software vector relocation, also read [SCB / VTOR](scb.md).

The device datasheet identifies USART1 and I2C1 for the factory bootloader. That is distinct from this repository's optional application bootloader.

Reference: [RM0490 Rev 6, ch 3](../../stm32c0-ref-manual.pdf#page=53); [DS13866 Rev 5](../../stm32c011f6.pdf#page=9) (local PDFs).

[Reference index](../README.md)
