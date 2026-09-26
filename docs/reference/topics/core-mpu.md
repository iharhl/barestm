# Memory protection unit

C011 includes an eight-region MPU. Configure it through privileged accesses;
regions determine access permissions and memory attributes. MPU registers describe
the currently selected region, not eight independent address blocks. See
[access conventions](conventions.md) and [memory ordering](core-memory.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [MPU_TYPE](#mpu_type--implementation) | Read MPU presence and supported region count. | ch 4.5.1 |
| [MPU_CTRL](#mpu_ctrl--global-control) | Enable protection and configure privileged/exception behavior. | ch 4.5.2 |
| [MPU_RNR](#mpu_rnr--region-selection) | Select the region accessed by RBAR and RASR. | ch 4.5.3 |
| [MPU_RBAR](#mpu_rbar--region-base) | Set a region's aligned base address and optionally select it. | ch 4.5.4 |
| [MPU_RASR](#mpu_rasr--region-attributes-and-size) | Set region size, access permissions and memory attributes. | ch 4.5.5 |

## Registers

### MPU_TYPE — implementation

Address: `0xE000ED90`. Reset: `0x00000800 with MPU present`. [PM0223 ch 4.5.1](../../stm32-cortexm0-mcus-programming-manual.pdf#page=66).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | Reserved | — | Reserved; preserve the reset value. |
| 23:16 | `IREGION` | r | 0: no separate instruction regions; instruction and data accesses share the same regions. |
| 15:8 | `DREGION` | r | Number of supported regions: 8 on C011. A value of 0 indicates no MPU. |
| 7:1 | Reserved | — | Reserved; preserve the reset value. |
| 0 | `SEPARATE` | r | 0: unified instruction/data memory map. |

### MPU_CTRL — global control

Address: `0xE000ED94`. Reset: `0x00000000`. [PM0223 ch 4.5.2](../../stm32-cortexm0-mcus-programming-manual.pdf#page=66).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:3 | Reserved | — | Reserved; hardware forces zero. |
| 2 | `PRIVDEFENA` | rw | With MPU enabled: 0 faults on accesses outside enabled regions; 1 permits privileged accesses through the default memory map as a lowest-priority background region. Unprivileged accesses still require a matching region. |
| 1 | `HFNMIENA` | rw | 0: bypass MPU in HardFault/NMI handlers; 1: enforce it in those handlers. Setting this while ENABLE = 0 is unpredictable. |
| 0 | `ENABLE` | rw | 0: MPU disabled, default memory map used. 1: MPU enabled; configure at least one usable region or enable the privileged background region. |

### MPU_RNR — region selection

Address: `0xE000ED98`. Reset: `Unknown`. [PM0223 ch 4.5.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=67).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:8 | Reserved | — | Reserved; keep clear. |
| 7:0 | `REGION` | rw | Select the region accessed through RBAR/RASR. Valid numbers are 0–7; higher values are not valid regions. RBAR writes with VALID = 1 also update this field. |

### MPU_RBAR — region base

Address: `0xE000ED9C`. Reset: unknown. [PM0223 ch 4.5.4](../../stm32-cortexm0-mcus-programming-manual.pdf#page=68).

<!-- field-table: width=32; N=8:32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:N | `ADDR` | rw | Region base bits. N = log2(region size in bytes) = RASR.SIZE + 1. Base must align to region size; at N = 32, the region covers all 4 GiB and has no address bits. |
| N-1:5 | Reserved | — | Reserved for the selected region size; hardware forces these low address bits to zero. |
| 4 | `VALID` | rw | Write 0: update the region selected by RNR, ignoring REGION here. Write 1: use REGION here and also update RNR. Reads return 0. |
| 3:0 | `REGION` | rw | Region number 0–7. Used on writes only when VALID = 1; reads return the current RNR selection. |

Select a power-of-two region size from 256 B to 4 GiB (N = 8–32), and align its base address to that size. For example, a 1 KiB region must start at a multiple of `0x400`. [Arm DDI 0484C ch 6.2](https://documentation-service.arm.com/static/60411750ee937942ba301773#page=42).

### MPU_RASR — region attributes and size

Address: `0xE000EDA0`. Reset: `Unknown; each region ENABLE resets to 0`. [PM0223 ch 4.5.5](../../stm32-cortexm0-mcus-programming-manual.pdf#page=69).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:29 | Reserved | — | Reserved; preserve the reset value. |
| 28 | `XN` | rw | 0: instruction fetches permitted, subject to access permissions; 1: execution prohibited. |
| 27 | Reserved | — | Reserved; hardware forces zero. |
| 26:24 | `AP` | rw | Privileged / unprivileged permissions:<br>`000`: none / none.<br>`001`: read-write / none.<br>`010`: read-write / read-only.<br>`011`: read-write / read-write.<br>`100`: reserved, unpredictable.<br>`101`: read-only / none.<br>`110`, `111`: read-only / read-only. |
| 23:19 | Reserved | — | Reserved; hardware forces zero. |
| 18 | `S` | rw | For normal memory (C = 1): 0 not shareable; 1 shareable. Ignored when C = 0. |
| 17 | `C` | rw | With B, selects memory type. C:B = 00 strongly ordered; 01 device; 10 normal write-through; 11 normal write-back. Strongly ordered/device regions are shareable; normal regions use S. |
| 16 | `B` | rw | Lower bit of C:B memory-type encoding above. Normal write-through/write-back attributes use no write allocate; this does not imply the MCU has a data cache. |
| 15:8 | `SRD` | rw | One bit per eighth of the region: 0 enables that subregion; 1 disables it. A disabled subregion falls through to another matching region or the permitted background map. |
| 7:6 | Reserved | — | Reserved; hardware forces zero. |
| 5:1 | `SIZE` | rw | Region size = 2^(SIZE + 1) bytes. Valid encodings are 7–31: 7 = 256 B, 9 = 1 KiB, 19 = 1 MiB, 29 = 1 GiB, 31 = 4 GiB. Values below 7 are not supported. |
| 0 | `ENABLE` | rw | 0: region disabled; 1: region participates in address matching. |

Higher-numbered overlapping regions take priority. Permission violations cause HardFault on Cortex-M0+. Use DSB/ISB around MPU reconfiguration as described in PM0223 ch 4.5.8; ensure executing code and its stack remain accessible.

[Reference index](../README.md)
