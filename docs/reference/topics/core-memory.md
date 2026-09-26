# Core memory ordering — quick reference

Distinguish normal memory, device memory and strongly ordered accesses; `volatile` alone does not express every hardware ordering requirement.

Use the instruction descriptions to select the required barrier:

| Instruction | Purpose |
|---|---|
| DMB | Enforce ordering of explicit memory accesses |
| DSB | Wait for preceding explicit memory accesses to complete |
| ISB | Synchronize subsequent instruction execution |

Read exact scope and restrictions in ch 3.7.3–3.7.5.

This core's memory model and [MPU](core-mpu.md) attributes are separate from STM32-specific Flash acceleration and peripheral clock rules.

Reference: [PM0223 Rev 9, ch 2.2](../../stm32-cortexm0-mcus-programming-manual.pdf#page=11) (local PDFs).

[Reference index](../README.md)
