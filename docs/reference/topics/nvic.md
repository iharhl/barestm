# Nested vectored interrupt controller

The NVIC controls external IRQ enable, pending state and priority. Peripheral flags
are acknowledged in their peripheral registers. Use privileged accesses; enable
and pending registers require word accesses, while priority registers also support
byte/halfword access. See [access conventions](conventions.md).

## Register index

| Register / layout | Purpose | Source chapter |
|---|---|---|
| [NVIC_ISER](#nvic_iser) | Enable external IRQs and read enable state. | ch 4.2.2 |
| [NVIC_ICER](#nvic_icer) | Disable external IRQs and read enable state. | ch 4.2.3 |
| [NVIC_ISPR](#nvic_ispr) | Pend external IRQs and read pending state. | ch 4.2.4 |
| [NVIC_ICPR](#nvic_icpr) | Clear external IRQ pending state. | ch 4.2.5 |
| [NVIC_IPR0](#nvic_ipr0) | Set priorities for implemented IRQs 0–3. | ch 4.2.6 |
| [NVIC_IPR1](#nvic_ipr1) | Set priorities for implemented IRQs 4–7. | ch 4.2.6 |
| [NVIC_IPR2](#nvic_ipr2) | Set priorities for implemented IRQs 8–11. | ch 4.2.6 |
| [NVIC_IPR3](#nvic_ipr3) | Set priorities for implemented IRQs 12–15. | ch 4.2.6 |
| [NVIC_IPR4](#nvic_ipr4) | Set priorities for implemented IRQs 16–19. | ch 4.2.6 |
| [NVIC_IPR5](#nvic_ipr5) | Set priorities for implemented IRQs 20–23. | ch 4.2.6 |
| [NVIC_IPR6](#nvic_ipr6) | Set priorities for implemented IRQs 24–27. | ch 4.2.6 |
| [NVIC_IPR7](#nvic_ipr7) | Set priorities for implemented IRQs 28–31. | ch 4.2.6 |

## Registers

### NVIC_ISER

Address: `0xE000E100`. Reset: `0x00000000`. [PM0223 ch 4.2.2](../../stm32-cortexm0-mcus-programming-manual.pdf#page=52).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | Reserved | — | IRQ 31 has no C011 peripheral source; keep clear. |
| 30 | Reserved | — | IRQ 30 has no C011 peripheral source; keep clear. |
| 29 | Reserved | — | IRQ 29 has no C011 peripheral source; keep clear. |
| 28 | `SETENA28` | rs | IRQ 28. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 27 | `SETENA27` | rs | IRQ 27. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 26 | Reserved | — | IRQ 26 has no C011 peripheral source; keep clear. |
| 25 | `SETENA25` | rs | IRQ 25. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 24 | Reserved | — | IRQ 24 has no C011 peripheral source; keep clear. |
| 23 | `SETENA23` | rs | IRQ 23. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 22 | `SETENA22` | rs | IRQ 22. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 21 | `SETENA21` | rs | IRQ 21. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 20 | Reserved | — | IRQ 20 has no C011 peripheral source; keep clear. |
| 19 | `SETENA19` | rs | IRQ 19. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 18 | Reserved | — | IRQ 18 has no C011 peripheral source; keep clear. |
| 17 | Reserved | — | IRQ 17 has no C011 peripheral source; keep clear. |
| 16 | `SETENA16` | rs | IRQ 16. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 15 | Reserved | — | IRQ 15 has no C011 peripheral source; keep clear. |
| 14 | `SETENA14` | rs | IRQ 14. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 13 | `SETENA13` | rs | IRQ 13. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 12 | `SETENA12` | rs | IRQ 12. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 11 | `SETENA11` | rs | IRQ 11. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 10 | `SETENA10` | rs | IRQ 10. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 9 | `SETENA9` | rs | IRQ 9. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 8 | Reserved | — | IRQ 8 has no C011 peripheral source; keep clear. |
| 7 | `SETENA7` | rs | IRQ 7. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 6 | `SETENA6` | rs | IRQ 6. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 5 | `SETENA5` | rs | IRQ 5. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 4 | `SETENA4` | rs | IRQ 4. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 3 | `SETENA3` | rs | IRQ 3. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 2 | `SETENA2` | rs | IRQ 2. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |
| 1 | Reserved | — | IRQ 1 has no C011 peripheral source; keep clear. |
| 0 | `SETENA0` | rs | IRQ 0. Write 1 to enable the corresponding IRQ; 0 has no effect. Read 1 means enabled, 0 disabled. Enabling a pending IRQ can immediately make it eligible to run. |

Bit n corresponds to external IRQ n. Slots without a C011 source are reserved; see [interrupt assignments](device-interrupts.md).

### NVIC_ICER

Address: `0xE000E180`. Reset: `0x00000000`. [PM0223 ch 4.2.3](../../stm32-cortexm0-mcus-programming-manual.pdf#page=53).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | Reserved | — | IRQ 31 has no C011 peripheral source; keep clear. |
| 30 | Reserved | — | IRQ 30 has no C011 peripheral source; keep clear. |
| 29 | Reserved | — | IRQ 29 has no C011 peripheral source; keep clear. |
| 28 | `CLRENA28` | rc_w1 | IRQ 28. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 27 | `CLRENA27` | rc_w1 | IRQ 27. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 26 | Reserved | — | IRQ 26 has no C011 peripheral source; keep clear. |
| 25 | `CLRENA25` | rc_w1 | IRQ 25. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 24 | Reserved | — | IRQ 24 has no C011 peripheral source; keep clear. |
| 23 | `CLRENA23` | rc_w1 | IRQ 23. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 22 | `CLRENA22` | rc_w1 | IRQ 22. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 21 | `CLRENA21` | rc_w1 | IRQ 21. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 20 | Reserved | — | IRQ 20 has no C011 peripheral source; keep clear. |
| 19 | `CLRENA19` | rc_w1 | IRQ 19. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 18 | Reserved | — | IRQ 18 has no C011 peripheral source; keep clear. |
| 17 | Reserved | — | IRQ 17 has no C011 peripheral source; keep clear. |
| 16 | `CLRENA16` | rc_w1 | IRQ 16. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 15 | Reserved | — | IRQ 15 has no C011 peripheral source; keep clear. |
| 14 | `CLRENA14` | rc_w1 | IRQ 14. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 13 | `CLRENA13` | rc_w1 | IRQ 13. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 12 | `CLRENA12` | rc_w1 | IRQ 12. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 11 | `CLRENA11` | rc_w1 | IRQ 11. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 10 | `CLRENA10` | rc_w1 | IRQ 10. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 9 | `CLRENA9` | rc_w1 | IRQ 9. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 8 | Reserved | — | IRQ 8 has no C011 peripheral source; keep clear. |
| 7 | `CLRENA7` | rc_w1 | IRQ 7. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 6 | `CLRENA6` | rc_w1 | IRQ 6. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 5 | `CLRENA5` | rc_w1 | IRQ 5. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 4 | `CLRENA4` | rc_w1 | IRQ 4. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 3 | `CLRENA3` | rc_w1 | IRQ 3. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 2 | `CLRENA2` | rc_w1 | IRQ 2. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |
| 1 | Reserved | — | IRQ 1 has no C011 peripheral source; keep clear. |
| 0 | `CLRENA0` | rc_w1 | IRQ 0. Write 1 to disable the corresponding IRQ; 0 has no effect. Read 1 means enabled, not disabled. Disabling does not erase pending state. |

Bit n corresponds to external IRQ n. Slots without a C011 source are reserved; see [interrupt assignments](device-interrupts.md).

### NVIC_ISPR

Address: `0xE000E200`. Reset: `0x00000000`. [PM0223 ch 4.2.4](../../stm32-cortexm0-mcus-programming-manual.pdf#page=53).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | Reserved | — | IRQ 31 has no C011 peripheral source; keep clear. |
| 30 | Reserved | — | IRQ 30 has no C011 peripheral source; keep clear. |
| 29 | Reserved | — | IRQ 29 has no C011 peripheral source; keep clear. |
| 28 | `SETPEND28` | rs | IRQ 28. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 27 | `SETPEND27` | rs | IRQ 27. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 26 | Reserved | — | IRQ 26 has no C011 peripheral source; keep clear. |
| 25 | `SETPEND25` | rs | IRQ 25. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 24 | Reserved | — | IRQ 24 has no C011 peripheral source; keep clear. |
| 23 | `SETPEND23` | rs | IRQ 23. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 22 | `SETPEND22` | rs | IRQ 22. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 21 | `SETPEND21` | rs | IRQ 21. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 20 | Reserved | — | IRQ 20 has no C011 peripheral source; keep clear. |
| 19 | `SETPEND19` | rs | IRQ 19. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 18 | Reserved | — | IRQ 18 has no C011 peripheral source; keep clear. |
| 17 | Reserved | — | IRQ 17 has no C011 peripheral source; keep clear. |
| 16 | `SETPEND16` | rs | IRQ 16. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 15 | Reserved | — | IRQ 15 has no C011 peripheral source; keep clear. |
| 14 | `SETPEND14` | rs | IRQ 14. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 13 | `SETPEND13` | rs | IRQ 13. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 12 | `SETPEND12` | rs | IRQ 12. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 11 | `SETPEND11` | rs | IRQ 11. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 10 | `SETPEND10` | rs | IRQ 10. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 9 | `SETPEND9` | rs | IRQ 9. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 8 | Reserved | — | IRQ 8 has no C011 peripheral source; keep clear. |
| 7 | `SETPEND7` | rs | IRQ 7. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 6 | `SETPEND6` | rs | IRQ 6. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 5 | `SETPEND5` | rs | IRQ 5. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 4 | `SETPEND4` | rs | IRQ 4. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 3 | `SETPEND3` | rs | IRQ 3. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 2 | `SETPEND2` | rs | IRQ 2. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |
| 1 | Reserved | — | IRQ 1 has no C011 peripheral source; keep clear. |
| 0 | `SETPEND0` | rs | IRQ 0. Write 1 to pend the corresponding IRQ; 0 has no effect. Read 1 means pending. An IRQ can become pending while disabled. |

Bit n corresponds to external IRQ n. Slots without a C011 source are reserved; see [interrupt assignments](device-interrupts.md).

### NVIC_ICPR

Address: `0xE000E280`. Reset: `0x00000000`. [PM0223 ch 4.2.5](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31 | Reserved | — | IRQ 31 has no C011 peripheral source; keep clear. |
| 30 | Reserved | — | IRQ 30 has no C011 peripheral source; keep clear. |
| 29 | Reserved | — | IRQ 29 has no C011 peripheral source; keep clear. |
| 28 | `CLRPEND28` | rc_w1 | IRQ 28. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 27 | `CLRPEND27` | rc_w1 | IRQ 27. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 26 | Reserved | — | IRQ 26 has no C011 peripheral source; keep clear. |
| 25 | `CLRPEND25` | rc_w1 | IRQ 25. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 24 | Reserved | — | IRQ 24 has no C011 peripheral source; keep clear. |
| 23 | `CLRPEND23` | rc_w1 | IRQ 23. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 22 | `CLRPEND22` | rc_w1 | IRQ 22. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 21 | `CLRPEND21` | rc_w1 | IRQ 21. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 20 | Reserved | — | IRQ 20 has no C011 peripheral source; keep clear. |
| 19 | `CLRPEND19` | rc_w1 | IRQ 19. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 18 | Reserved | — | IRQ 18 has no C011 peripheral source; keep clear. |
| 17 | Reserved | — | IRQ 17 has no C011 peripheral source; keep clear. |
| 16 | `CLRPEND16` | rc_w1 | IRQ 16. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 15 | Reserved | — | IRQ 15 has no C011 peripheral source; keep clear. |
| 14 | `CLRPEND14` | rc_w1 | IRQ 14. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 13 | `CLRPEND13` | rc_w1 | IRQ 13. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 12 | `CLRPEND12` | rc_w1 | IRQ 12. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 11 | `CLRPEND11` | rc_w1 | IRQ 11. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 10 | `CLRPEND10` | rc_w1 | IRQ 10. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 9 | `CLRPEND9` | rc_w1 | IRQ 9. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 8 | Reserved | — | IRQ 8 has no C011 peripheral source; keep clear. |
| 7 | `CLRPEND7` | rc_w1 | IRQ 7. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 6 | `CLRPEND6` | rc_w1 | IRQ 6. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 5 | `CLRPEND5` | rc_w1 | IRQ 5. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 4 | `CLRPEND4` | rc_w1 | IRQ 4. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 3 | `CLRPEND3` | rc_w1 | IRQ 3. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 2 | `CLRPEND2` | rc_w1 | IRQ 2. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |
| 1 | Reserved | — | IRQ 1 has no C011 peripheral source; keep clear. |
| 0 | `CLRPEND0` | rc_w1 | IRQ 0. Write 1 to clear pending state; 0 has no effect. Read 1 means pending. A still-asserted peripheral source may pend the IRQ again. |

Bit n corresponds to external IRQ n. Slots without a C011 source are reserved; see [interrupt assignments](device-interrupts.md).

### NVIC_IPR0

Address: `0xE000E400`. Reset: `0x00000000`. [PM0223 ch 4.2.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PRI_3` | rw | Priority of IRQ 3. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 29:24 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 23:22 | `PRI_2` | rw | Priority of IRQ 2. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 21:16 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 15:14 | Reserved | — | IRQ 1 has no C011 peripheral source. |
| 13:8 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 7:6 | `PRI_0` | rw | Priority of IRQ 0. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 5:0 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |

An IRQ without a C011 source has no usable priority field; see [interrupt assignments](device-interrupts.md).

### NVIC_IPR1

Address: `0xE000E404`. Reset: `0x00000000`. [PM0223 ch 4.2.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PRI_7` | rw | Priority of IRQ 7. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 29:24 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 23:22 | `PRI_6` | rw | Priority of IRQ 6. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 21:16 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 15:14 | `PRI_5` | rw | Priority of IRQ 5. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 13:8 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 7:6 | `PRI_4` | rw | Priority of IRQ 4. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 5:0 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |

An IRQ without a C011 source has no usable priority field; see [interrupt assignments](device-interrupts.md).

### NVIC_IPR2

Address: `0xE000E408`. Reset: `0x00000000`. [PM0223 ch 4.2.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PRI_11` | rw | Priority of IRQ 11. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 29:24 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 23:22 | `PRI_10` | rw | Priority of IRQ 10. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 21:16 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 15:14 | `PRI_9` | rw | Priority of IRQ 9. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 13:8 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 7:6 | Reserved | — | IRQ 8 has no C011 peripheral source. |
| 5:0 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |

An IRQ without a C011 source has no usable priority field; see [interrupt assignments](device-interrupts.md).

### NVIC_IPR3

Address: `0xE000E40C`. Reset: `0x00000000`. [PM0223 ch 4.2.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | Reserved | — | IRQ 15 has no C011 peripheral source. |
| 29:24 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 23:22 | `PRI_14` | rw | Priority of IRQ 14. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 21:16 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 15:14 | `PRI_13` | rw | Priority of IRQ 13. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 13:8 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 7:6 | `PRI_12` | rw | Priority of IRQ 12. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 5:0 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |

An IRQ without a C011 source has no usable priority field; see [interrupt assignments](device-interrupts.md).

### NVIC_IPR4

Address: `0xE000E410`. Reset: `0x00000000`. [PM0223 ch 4.2.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PRI_19` | rw | Priority of IRQ 19. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 29:24 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 23:22 | Reserved | — | IRQ 18 has no C011 peripheral source. |
| 21:16 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 15:14 | Reserved | — | IRQ 17 has no C011 peripheral source. |
| 13:8 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 7:6 | `PRI_16` | rw | Priority of IRQ 16. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 5:0 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |

An IRQ without a C011 source has no usable priority field; see [interrupt assignments](device-interrupts.md).

### NVIC_IPR5

Address: `0xE000E414`. Reset: `0x00000000`. [PM0223 ch 4.2.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PRI_23` | rw | Priority of IRQ 23. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 29:24 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 23:22 | `PRI_22` | rw | Priority of IRQ 22. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 21:16 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 15:14 | `PRI_21` | rw | Priority of IRQ 21. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 13:8 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 7:6 | Reserved | — | IRQ 20 has no C011 peripheral source. |
| 5:0 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |

An IRQ without a C011 source has no usable priority field; see [interrupt assignments](device-interrupts.md).

### NVIC_IPR6

Address: `0xE000E418`. Reset: `0x00000000`. [PM0223 ch 4.2.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | `PRI_27` | rw | Priority of IRQ 27. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 29:24 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 23:22 | Reserved | — | IRQ 26 has no C011 peripheral source. |
| 21:16 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 15:14 | `PRI_25` | rw | Priority of IRQ 25. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 13:8 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 7:6 | Reserved | — | IRQ 24 has no C011 peripheral source. |
| 5:0 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |

An IRQ without a C011 source has no usable priority field; see [interrupt assignments](device-interrupts.md).

### NVIC_IPR7

Address: `0xE000E41C`. Reset: `0x00000000`. [PM0223 ch 4.2.6](../../stm32-cortexm0-mcus-programming-manual.pdf#page=54).

<!-- field-table: width=32 -->

| Bits | Name | Type | Function |
|---|---|---|---|
| 31:30 | Reserved | — | IRQ 31 has no C011 peripheral source. |
| 29:24 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 23:22 | Reserved | — | IRQ 30 has no C011 peripheral source. |
| 21:16 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 15:14 | Reserved | — | IRQ 29 has no C011 peripheral source. |
| 13:8 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |
| 7:6 | `PRI_28` | rw | Priority of IRQ 28. Two implemented bits: `00` highest priority, then `01`, `10`, `11` lowest. These correspond to priority-byte values 0, 64, 128, 192. |
| 5:0 | Reserved | — | Unimplemented priority bits; read zero and ignore writes. |

An IRQ without a C011 source has no usable priority field; see [interrupt assignments](device-interrupts.md).

[Reference index](../README.md)
