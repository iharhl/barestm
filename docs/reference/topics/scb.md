# System control block

The SCB identifies the core, controls system exceptions and sleep, relocates vectors,
and requests reset. Use privileged accesses. External interrupt controls belong to
[NVIC](nvic.md); low-power device settings belong to [PWR](pwr.md).

Each register below has its own complete bit layout, including reserved ranges.
Access notation is defined in [conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [CPUID](#cpuid--processor-identification) | Identify the core, architecture and revision. | ch 4.3.2 |
| [ICSR](#icsr--interrupt-control-and-state) | Read exception state and pend or clear system exceptions. | ch 4.3.3 |
| [VTOR](#vtor--vector-table-offset) | Set the vector table base address. | ch 4.3.4 |
| [AIRCR](#aircr--application-interrupt-and-reset-control) | Request a system reset using the required write key. | ch 4.3.5 |
| [SCR](#scr--system-control) | Select sleep behavior and event generation. | ch 4.3.6 |
| [CCR](#ccr--configuration-and-control) | Read fixed stack-alignment and unaligned-access behavior. | ch 4.3.7 |
| [SHPR2](#shpr2--svcall-priority) | Set SVCall priority. | ch 4.3.8 |
| [SHPR3](#shpr3--pendsv-and-systick-priorities) | Set PendSV and SysTick priorities. | ch 4.3.8 |

## Registers

### CPUID — processor identification

Address: `0xE000ED00`. Reset: `0x410CC601`. [PM0223 ch 4.3.2](../../stm32-cortexm0-mcus-programming-manual.pdf#page=57).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:24 | `IMPLEMENTER` | r | Implementer code: `0x41` identifies Arm. |
| 23:20 | `VARIANT` | r | Major core revision: `0x0` gives r0 in the rNpM revision notation. |
| 19:16 | `ARCHITECTURE` | r | Architecture code: `0xC` identifies Armv6-M. |
| 15:4 | `PARTNO` | r | Processor part number: `0xC60` identifies Cortex-M0+. |
| 3:0 | `REVISION` | r | Minor core revision: `0x1` gives p1; the documented core is r0p1. |

### ICSR — interrupt control and state

Address: `0xE000ED04`. Reset: `0x00000000`. [PM0223 ch 4.3.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=57).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | `NMIPENDSET` | rw | Write 1 to pend NMI; writing 0 does nothing. Reads report pending state. Exception entry clears the request unless NMI has been asserted again. |
| 30:29 | Reserved | — | Reserved; preserve the reset value. |
| 28 | `PENDSVSET` | rw | Write 1 to pend PendSV; read 1 means pending. Writing 0 has no effect. |
| 27 | `PENDSVCLR` | w | Write 1 to clear PendSV pending state; 0 has no effect. |
| 26 | `PENDSTSET` | rw | Write 1 to pend SysTick; read 1 means pending. Writing 0 has no effect. |
| 25 | `PENDSTCLR` | w | Write 1 to clear SysTick pending state; 0 has no effect. Read value is unspecified. |
| 24 | Reserved | — | Reserved; preserve the reset value. |
| 23 | `ISRPREEMPT` | r | Debug-halt status: 1 means a pending exception will be serviced when execution resumes. |
| 22 | `ISRPENDING` | r | 1 means an external interrupt is pending; 0 means none. |
| 21 | Reserved | — | Reserved; preserve the reset value. |
| 20:12 | `VECTPENDING` | r | Highest-priority pending enabled exception number; 0 means none. External IRQ number = exception number − 16. |
| 11:9 | Reserved | — | Reserved; preserve the reset value. |
| 8:0 | `VECTACTIVE` | r | Current exception number; 0 means Thread mode. External IRQ number = exception number − 16. |

Use ICSR to inspect active and pending exceptions and to request or cancel PendSV/SysTick. Write action masks directly; setting and clearing the same pending exception in one write is unpredictable. ISRPREEMPT reports debug-halt state. [Arm DDI 0419E ch B3.2.4](https://documentation-service.arm.com/static/5f8ff05ef86e16515cdbf826#page=230); [source notes](../REVIEW.md#scb-source-inconsistencies).

### VTOR — vector table offset

Address: `0xE000ED08`. Reset: `0x00000000`. [PM0223 ch 4.3.4](../../stm32-cortexm0-mcus-programming-manual.pdf#page=59).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:7 | `TBLOFF` | rw | Vector-table base address. Implemented address bits are 31:8; keep bit 7 clear for 256-byte alignment. Populate the new table before changing its base. |
| 6:0 | Reserved | — | Reserved; write zero to preserve vector-table alignment. |

### AIRCR — application interrupt and reset control

Address: `0xE000ED0C`. Reset: `0xFA050000`. [PM0223 ch 4.3.5](../../stm32-cortexm0-mcus-programming-manual.pdf#page=60).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:16 | `VECTKEY` | rw | Every write must supply `0x05FA`; otherwise the write is ignored. Reads return `0xFA05`, so do not reuse readback as the write key. |
| 15 | `ENDIANNESS` | r | 0: little-endian data accesses. Cortex-M0+ in this device is little-endian. |
| 14:3 | Reserved | — | Reserved; preserve the reset value. |
| 2 | `SYSRESETREQ` | w | Write 1 with the correct VECTKEY to request system reset; 0 has no action. Reads as 0. Debug circuitry is not reset by this request. |
| 1 | `VECTCLRACTIVE` | w | Reserved for debug use; application writes must put 0 here. Reads as 0. |
| 0 | Reserved | — | Reserved; preserve the reset value. |

### SCR — system control

Address: `0xE000ED10`. Reset: `0x00000000`. [PM0223 ch 4.3.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=60).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:5 | Reserved | — | Reserved; preserve the reset value. |
| 4 | `SEVONPEND` | rw | 0: only enabled interrupts/events wake WFE. 1: an interrupt entering pending state generates an event even if disabled or too low priority to run. |
| 3 | Reserved | — | Reserved; preserve the reset value. |
| 2 | `SLEEPDEEP` | rw | 0: normal sleep; 1: deep sleep. Device-level PWR controls select the deep-sleep mode. |
| 1 | `SLEEPONEXIT` | rw | 0: return to Thread mode normally. 1: enter sleep when exception return would resume Thread mode. |
| 0 | Reserved | — | Reserved; preserve the reset value. |

### CCR — configuration and control

Address: `0xE000ED14`. Reset: `0x00000208`. [PM0223 ch 4.3.7](../../stm32-cortexm0-mcus-programming-manual.pdf#page=61).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:10 | Reserved | — | Reserved; keep clear. |
| 9 | `STKALIGN` | r | Fixed at 1: exception entry uses 8-byte stack alignment. Stacked xPSR bit 9 records any alignment adjustment so exception return can undo it. |
| 8:4 | Reserved | — | Reserved; keep clear. |
| 3 | `UNALIGN_TRP` | r | Fixed at 1: unaligned word or halfword accesses generate HardFault. |
| 2:0 | Reserved | — | Reserved; keep clear. |

CCR reports fixed core behavior: exception entry aligns the stack to 8 bytes, and unaligned word or halfword accesses cause HardFault. These settings are always enabled and cannot be changed by software. [Arm DDI 0419E ch B3.2.8](https://documentation-service.arm.com/static/5f8ff05ef86e16515cdbf826#page=235).

### SHPR2 — SVCall priority

Address: `0xE000ED1C`. Reset: `0x00000000`. [PM0223 ch 4.3.8](../../stm32-cortexm0-mcus-programming-manual.pdf#page=61).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PRI_11` | rw | SVCall priority. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 29:0 | Reserved | — | Reserved/unimplemented; reads as zero and ignores writes. |

### SHPR3 — PendSV and SysTick priorities

Address: `0xE000ED20`. Reset: `0x00000000`. [PM0223 ch 4.3.8](../../stm32-cortexm0-mcus-programming-manual.pdf#page=62).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PRI_15` | rw | SysTick priority. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 29:24 | Reserved | — | Unimplemented priority bits; read as zero and ignore writes. |
| 23:22 | `PRI_14` | rw | PendSV priority. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 21:0 | Reserved | — | Reserved/unimplemented; reads as zero and ignores writes. |

[Reference index](../README.md)
