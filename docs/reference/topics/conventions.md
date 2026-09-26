# Register access conventions — quick reference

Read access semantics per **field**, not just per register. A register can mix ordinary RW fields with write-to-clear or read-side-effect fields.

| Source notation | Meaning |
|---|---|
| rw / r / w | Read-write / read-only / write-only |
| rc_w1 | Write 1 to clear; writing 0 has no effect |
| rc_w0 | Write 0 to clear; writing 1 has no effect |
| rc_w | Any write clears |
| rc_r / rs_r | Reading clears / reading sets |
| rs | Write 1 to set; writing 0 has no effect |
| rwo | Write once until reset |
| rt_w1 | Write 1 triggers an action |
| rw/w | Mixed source access labels; Function identifies the affected bits and any discrepancy |
| — | Reserved; not an ordinary software-accessible field |
| X / U in reset values | Undefined / unchanged |

Keep reserved bits at the value required by that register. Reset values containing `X`, `U`, factory data, or conditional values must not be replaced with zero.

Derived coding guidance: avoid read-modify-write on flag-clear, trigger, and set/clear registers unless their documented semantics permit it. Write the intended action mask directly.

## Reading field tables

`Bits` gives the bit position or inclusive range within the named register. Port/channel
formulas use the pin or channel index defined next to the table. `Type` uses the access
notations above. `Function` includes useful encodings and side effects; bit patterns
such as `00` and `101` are binary, `0x` values are hexadecimal, and numeric ranges
are decimal. `x` in an encoding is a don't-care bit.

Peripheral offsets are relative to the base stated on the topic page; core and factory
registers use absolute addresses. Each field table covers one entire source layout,
including reserved ranges. Alternate input/output, FIFO and remapped-counter layouts
are separate tables. Noncontiguous fields use comma-separated positions (for example,
`16, 6:4`); these are parts of one field, not fields from different registers.

A shared instance name such as `TIMx` or `GPIOx` follows the manual's register family;
the topic states which instances apply. Bits that belong only to other C0 products
are explicitly reserved on C011. Package bonding is a separate restriction.

Reserved bits have type `—`; preserve their documented reset value. Unimplemented
priority bits read zero and ignore writes where stated. A 16-bit source layout covers
bits 15:0; it does not authorize wider accesses. Observe peripheral-disable, unlock
and sequencing requirements even when a field is marked `rw`.

Reference: [RM0490 Rev 6, ch 1](../../stm32c0-ref-manual.pdf#page=41) (local PDFs).

[Reference index](../README.md)
