# Core conventions and overview — quick reference

The programming manual describes the CPU programming model, instruction set and core peripherals. CPU special registers use instructions; NVIC/SCB/SysTick/MPU registers use memory-mapped addresses.

Read [register access conventions](conventions.md) before interpreting per-field RW, write-clear and read-clear annotations. Required privilege is part of a register's contract.

The core manual spans multiple STM32 families. Device-specific clocks, calibration and implemented peripherals require RM0490/DS13866 confirmation.

Reference: [PM0223 Rev 9, ch 1](../../stm32-cortexm0-mcus-programming-manual.pdf#page=2) (local PDFs).

[Reference index](../README.md)
