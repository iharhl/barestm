# Cortex-M0+ instruction set — quick reference

Use this mnemonic map to find the instruction family you need. Check operand restrictions and flag effects before writing assembly.

| Task | Instructions / chapters |
|---|---|
| Memory and stack access | ADR, LDR, STR, LDM, STM, PUSH, POP; ch 3.4 |
| Arithmetic and bit manipulation | ADD, SUB, AND, ORR, shifts, comparisons; ch 3.5 |
| Calls and branches | B, BL, BX, BLX; ch 3.6 |
| Interrupt masks / special registers | CPS, MRS, MSR; ch 3.7 |
| Ordering / sleep | DMB, DSB, ISB, SEV, WFE, WFI; ch 3.7 |

Do not assume an instruction or operand form from another Cortex-M architecture is supported here.

Reference: [PM0223 Rev 9, ch 3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=23) (local PDFs).

[Reference index](../README.md)
