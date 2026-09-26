# SysTick

A 24-bit core downcounter, independent of the peripheral timers. Use privileged,
word-sized accesses. Initialize reload, clear CURRENT, then enable the counter
and (if needed) its exception. Access types follow [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [STK_CSR](#stk_csr--control-and-status) | Enable the counter, choose its clock and read the count event. | ch 4.4.1 |
| [STK_RVR](#stk_rvr--reload) | Set the reload value and repeating period. | ch 4.4.2 |
| [STK_CVR](#stk_cvr--current-value) | Read the current count or clear it to restart timing. | ch 4.4.3 |
| [STK_CALIB](#stk_calib--calibration) | Read product-specific clock calibration information. | ch 4.4.4 |

## Registers

### STK_CSR — control and status

Address: `0xE000E010`. Reset: `0x00000000`. [PM0223 ch 4.4.1](../../stm32-cortexm0-mcus-programming-manual.pdf#page=63).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:17 | Reserved | — | Reserved; preserve the reset value. |
| 16 | `COUNTFLAG` | rc_r | 1: counter reached zero since the last CSR read; reading CSR clears this flag. This flag is separate from exception pending state. |
| 15:3 | Reserved | — | Reserved; preserve the reset value. |
| 2 | `CLKSOURCE` | rw | 0: reference clock (HCLK/8 per the product description); 1: processor clock. Clock/calibration documentation conflicts are recorded in the source review. |
| 1 | `TICKINT` | rw | 0: no SysTick exception request; 1: request the exception on the 1-to-0 countdown transition. |
| 0 | `ENABLE` | rw | 0: counting disabled; 1: counting enabled. After reaching zero, the next tick reloads RVR. |

### STK_RVR — reload

Address: `0xE000E014`. Reset: `Unknown`. [PM0223 ch 4.4.2](../../stm32-cortexm0-mcus-programming-manual.pdf#page=63).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:0 | `RELOAD` | rw | Reload value 0–0xFFFFFF. For N clock cycles per period, use N − 1. A zero reload produces no normal 1-to-0 event. |

### STK_CVR — current value

Address: `0xE000E018`. Reset: `Unknown`. [PM0223 ch 4.4.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=64).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:0 | `CURRENT` | rc_w | Reads return the current count. Any write clears the count to zero and clears CSR.COUNTFLAG; it does not load the written value. |

### STK_CALIB — calibration

Address: `0xE000E01C`. Reset: `Product-dependent; see note`. [PM0223 ch 4.4.4](../../stm32-cortexm0-mcus-programming-manual.pdf#page=64).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `NOREF` | r | Reference-clock availability: 0 indicates a reference clock; 1 indicates none. PM0223 reset/prose disagree about the fixed value. |
| 30 | `SKEW` | r | 0: exact calibration; 1: calibration is inexact. PM0223 says this bit reads 1. |
| 29:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:0 | `TENMS` | r | Product-specific calibration count. Despite the field name, PM0223 describes a 1 ms interval at maximum HCLK/8; RM0490 gives value 1000. Do not infer a clock rate from this field alone. |

See [calibration discrepancy](../REVIEW.md#systick-calibration). Configure reload from the known clock frequency rather than assuming the calibration is usable.

[Reference index](../README.md)
