# Infrared timer interface — quick reference

IRTIM combines timer signals to generate the infrared output. It is shown in the C011 block diagram. Use ch 21 for the timer composition and routing, then configure the contributing timer registers.

IRTIM uses the contributing timers rather than a separate register block. Check `IR_OUT` alternate-function availability in the [pin guide](pins.md).

Reference: [RM0490 Rev 6, ch 21](../../stm32c0-ref-manual.pdf#page=631); [DS13866 Rev 5](../../stm32c011f6.pdf#page=10) (local PDFs).

[Reference index](../README.md)
