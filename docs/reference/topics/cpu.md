# CPU registers, stacks and privilege

These are CPU registers, not memory-mapped peripheral registers. Access special
registers using MRS/MSR and the documented privilege rules. APSR, IPSR and EPSR are
views of the combined xPSR; their reserved bits are shown separately as in PM0223.
See [access conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [R0–R12](#r0r12--general-purpose-registers) | Hold general-purpose operands and results. | ch 2.1.3 |
| [R13 / SP](#r13--sp--stack-pointer) | Address the active main or process stack. | ch 2.1.3 |
| [R14 / LR](#r14--lr--link-register) | Hold the subroutine return address or exception-return code. | ch 2.1.3 |
| [R15 / PC](#r15--pc--program-counter) | Identify the current instruction address and control execution flow. | ch 2.1.3 |
| [APSR](#apsr--application-status) | Read or update arithmetic condition flags. | ch 2.1.3 |
| [IPSR](#ipsr--exception-status) | Identify the active exception, or Thread mode. | ch 2.1.3 |
| [EPSR](#epsr--execution-status) | Represent the processor's Thumb execution state. | ch 2.1.3 |
| [PRIMASK](#primask--exception-masking) | Mask activation of configurable-priority exceptions. | ch 2.1.3 |
| [CONTROL](#control--thread-privilege-and-stack) | Select Thread-mode privilege and stack pointer. | ch 2.1.3 |

## Registers

### R0–R12 — general-purpose registers

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=6). Reset: unknown.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `VALUE` | rw | 32-bit working value. Instruction encodings differ in their support for low registers R0–R7 and high registers R8–R12. |

### R13 / SP — stack pointer

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=6). MSP initially loads the first vector-table word; PSP reset value is unknown.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:2 | `SP` | rw | Word-aligned stack address. Thread mode selects MSP or PSP through CONTROL.SPSEL; Handler mode always uses MSP. |
| 1:0 | Reserved | — | Always zero; stack pointer is word aligned. |

### R14 / LR — link register

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=6). Reset: unknown.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:0 | `LR` | rw | Subroutine return address. On exception entry, receives an EXC_RETURN code indicating exception-return behavior; see the exception guide. |

### R15 / PC — program counter

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=6). Reset: reset-vector address with bit 0 cleared.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | `PC` | rw | Instruction address. Reading PC in an instruction normally gives the current instruction address + 4; branch semantics depend on the instruction. |
| 0 | `Bit 0` | r | Reads as 0 because instructions are halfword aligned. A branch/exchange target carries Thumb state in its bit 0; that target bit must be 1. |

### APSR — application status

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=8). Flags are updated by relevant instructions or MSR APSR.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `N` | rw | Negative flag: 1 when the flag-setting result is negative. |
| 30 | `Z` | rw | Zero flag: 1 when the flag-setting result is zero. |
| 29 | `C` | rw | Carry flag. Addition sets it on carry-out; subtraction uses it for no-borrow. Shifts can supply the last shifted-out bit. |
| 28 | `V` | rw | Signed-overflow flag: 1 when a signed result is outside the representable range. |
| 27:0 | Reserved | — | Reserved; preserve the reset value. |

### IPSR — exception status

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=8). Reset: `0x00000000`. Writes are ignored.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:6 | Reserved | — | Reserved; preserve the reset value. |
| 5:0 | `EXCEPTION` | r | 0 Thread mode; 2 NMI; 3 HardFault; 11 SVCall; 14 PendSV; 15 SysTick; 16–47 external IRQ0–IRQ31. Values 1, 4–10, 12–13 and 48–63 are reserved. Device IRQ slots without a source are also reserved. |

### EPSR — execution status

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=9). Initial T comes from reset-vector bit 0.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:25 | Reserved | — | Reserved; preserve the reset value. |
| 24 | `T` | r | Thumb-state bit. Execution requires T = 1; attempting to execute with T = 0 causes HardFault. MRS does not expose the live EPSR value: EPSR bits read as zero and MSR writes are ignored. |
| 23:0 | Reserved | — | Reserved; preserve the reset value. |

### PRIMASK — exception masking

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=9). Reset: `0x00000000`.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `PM` | rw | 0: configurable-priority exceptions may activate normally. 1: masks their activation; NMI and HardFault remain eligible. Privileged MRS/MSR or CPS instructions control it. |

Save PRIMASK before entering a critical section and restore it afterward; unconditional re-enabling loses the caller’s previous mask state.

### CONTROL — Thread privilege and stack

[PM0223 ch 2.1.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=10). Reset: `0x00000000`.

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:2 | Reserved | — | Reserved; preserve the reset value. |
| 1 | `SPSEL` | rw | Thread mode: 0 selects MSP; 1 selects PSP. Handler mode uses MSP regardless. Writes require the appropriate privileged Thread-mode context. |
| 0 | `nPRIV` | rw | Thread mode: 0 privileged; 1 unprivileged. Unprivileged code cannot clear nPRIV to regain privilege; an exception handler must do so. |

Execute ISB after changing CONTROL. Handler mode is always privileged. See [exceptions](exceptions.md) for stacked context and EXC_RETURN.

[Reference index](../README.md)
