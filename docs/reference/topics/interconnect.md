# Peripheral interconnect — quick reference

Hardware triggers connect timers, ADC and other peripherals without software intervention. Configure the source signal and the receiving peripheral to select the same route.

Use only routes whose source and destination exist on C011. Timer instance availability comes from DS13866 Table 7.

For a concrete configuration, follow the route here, then read both endpoint register descriptions in their topic pages.

Reference: [RM0490 Rev 6, ch 10](../../stm32c0-ref-manual.pdf#page=218); [DS13866 Rev 5](../../stm32c011f6.pdf#page=21) (local PDFs).

[Reference index](../README.md)
