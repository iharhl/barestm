/* STM32C011xx / Cortex-M0+: VTOR TBLOFF is 128-byte aligned; 48 vectors. */
ASSERT((ADDR(.isr_vector) % 128) == 0,
       "image vector table must be 128-byte aligned")
ASSERT(SIZEOF(.isr_vector) == 192,
       "image vector table must contain 48 words")
