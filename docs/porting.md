# Adding a device pack

Only `device/stm32c011xx/` exists today. This is a rough guide on
how to add another device pack.

## Checklist

1. Create `device/<part>/`.
2. Add to `_STM32_KNOWN_DEVICES` in the root `CMakeLists.txt`.
3. `device.cmake` must set:
   - `STM32_DEVICE_DIR`, `STM32_DEVICE_LINKER_DIR`
   - `STM32_CPU` (e.g. `cortex-m0plus`)
   - `STM32_JLINK_DEVICE`
   - `STM32_FLASH_BASE`, `STM32_FW_BASE`, `STM32_FLASH_SIZE`,
     `STM32_SRAM_SIZE`, `STM32_BL_SIZE`, `STM32_BOOTDATA_SIZE`
   - `SYSTEM_CORE_CLOCK_HZ`
   - `barestm::compile_options`
   - `include()` of its core's `device/arch/<arch>/arch.cmake`, then
     `barestm::device` with `STM32_DEVICE_DIR` and `STM32_ARCH_DIR` as
     include directories (copy the C011 pack)
4. Headers:
    - `device.h` - includes `layout.h` + the register map; defines
      `STM32_IRQ_COUNT` / `STM32_VECTOR_COUNT` /
      `STM32_VECTOR_TABLE_SIZE` (must match `SIZEOF(.isr_vector)` in
      `linker/ivt.ld`)
    - `layout.h` - flash/RAM/bootloader/footer/boot-data constants,
      `FW_MAGIC`, `FW_MAGIC_SIZE`, `FW_FOOTER_BASE`, `FW_START_PAGE`,
      `FLASH_PAGE_SIZE`, `FLASH_PAGE_COUNT`, `FLASH_PROGRAM_SIZE`,
      `FLASH_ERASED_BYTE`
    - register map (whatever the drivers need; core registers come from
      the arch's `scs.h`, which the map includes), plus the reset-cause
      mapping read by `bootdata_init()`:
      `RESET_FLAGS_REG`, `RESET_FLAGS_RMVF` and
      `RESET_CAUSE_FROM_FLAGS(flags)`, which turns the flags into
      `RESET_CAUSE_*` bits (leave out causes the part cannot report).
      `bootdata_test.c` checks each flag of the C011 mapping.
      Also the LSE control read by `rcc_lse_start()`: `RCC_LSE_REG`,
      `RCC_LSE_ON` / `RCC_LSE_RDY` / `RCC_LSE_BYP`, `RCC_LSE_DRIVE_MASK`,
      and the part's drive levels as register values (`RCC_LSE_DRIVE_*`,
      including `RCC_LSE_DRIVE_DEFAULT` and `RCC_LSE_DRIVE_HIGH`). Take the
      field width from the RM, not the SVD (C0 LSEDRV is one bit). A part
      that needs PWR `DBP` before writing `RCC_BDCR`, or has no drive field
      (F1, most F4), needs changes in `rcc.c`.
5. `vectors.c` - the `.isr_vector` table, a weak `isr_default` that calls
   `crash_dump_save(0, 0U, cpu_get_ipsr(), 0U)`, and weak `isr_default`
   aliases for SVCall, PendSV, SysTick and every device IRQ. Unused slots that the RM
   marks as reserved should be hard-zero.
6. Linker:
   - `linker/handoff.ld` / `linker/direct.ld` / `linker/bootloader.ld` -
     MEMORY only, then `INCLUDE sections.ld` and `INCLUDE ivt.ld`
   - `linker/ivt.ld` — VTOR alignment and `SIZEOF(.isr_vector)`
7. Drivers: `drivers/CMakeLists.txt` lists the C0 sources directly, with no
   per-family selection yet. If FLASH, RCC, or USART differ from C0, add
   `drivers/<family>/` and make that list depend on the pack; the C0 drivers
   stay as they are for C011. Console UART pins stay in `usart_console_init`
   (C011: PA0/PA1), not in the register map. The flash driver implements
   `flash_program()` for the pack's `FLASH_PROGRAM_SIZE` (C0, G0, L4: 8 bytes;
   F1: 2 bytes); the bootloader's `iap.c` programs exactly one granule per
   call and is granule-agnostic.
8. `layout.h` and the Python tools must set a new `FW_MAGIC` for this part.
   `tools/layout.py` only holds the C011 values, so it needs per-device
   layouts first. IAP rejects images whose footer magic does not match, so a
   pack that reuses `"C011"` would accept C011 images. Do not derive the magic
   from the CMake `STM32_DEVICE` string.
9. Host tests: parameterize `DEVICE_DIR` / `ARCH_DIR` in `tests/CMakeLists.txt`
   and the pytest helpers that hardcode `device/stm32c011xx` and
   `device/arch/armv6m`; the ARM tree already
   follows `STM32_DEVICE`, the host tree does not. Integration tests that
   encode reserved IRQ holes stay next to that pack's facts.
10. If `STM32_CPU` is not `cortex-m0plus`, add a matching
    `rtos_port_<cpu>.c` / `rtos_switch_<cpu>.S` and a branch in
    [`rtos/CMakeLists.txt`](../rtos/CMakeLists.txt).
11. If the core is not ARMv6-M, add `device/arch/<arch>/` with the same files as
    [`device/arch/armv6m/`](../device/arch/armv6m/): `arch.cmake`, `cpu.h`,
    `interrupts.h`, `scs.h`, `exc_isr.h`, `exc_entry.S`, `enter_image.S`. The crash
    record offsets come from `crash_dump.h`, which is assembler-safe.

Core and service files (`isr_reset`, CRT, crash dump, malloc, `sections.ld`)
should not name a part. The pack implements a core interface (`ivt_entry_t` stays
in `startup.h`; vector count and the IRQ table live in the pack).
`fw_jump()` clears NVIC from `STM32_IRQ_COUNT`; the arch's `scs.h`
must expose `NVIC_ICER` / `NVIC_ICPR` as indexable, contiguous 32-bit
word arrays covering that many interrupts (ARMv6-M: 1 word; v7-M:
8 words, contiguous ICER0-7 / ICPR0-7), plus `NVIC_IRQS_PER_WORD` and
`NVIC_ALL_IRQS_MASK`. A v7-M / v8-M Mainline
pack must add FPU / BASEPRI / MPU teardown in `jump.c` (CMake refuses
`STM32_CPU` other than `cortex-m0plus` until those extras exist), and
that arch's `scs.h` must define `SCB_CFSR`, `SCB_HFSR`, `SCB_MMFAR`, and
`SCB_BFAR`; capture and the UART report already include them under `CRASH_DUMP_HAS_FAULT_STATUS`
(`crash_dump.h`). Those cores can also read DHCSR, so `system_halt()`
could `bkpt` when a debugger is attached (TODO in
`system.h`); ARMv6-M and v8-M Baseline stay `wfi` only.

## When adding another MCU

Do these before treating a second pack as done. They are unnecessary while
only C011 exists.

1. **One source for partition numbers.** Flash/RAM/BL/boot-data sizes are copied
   in `device.cmake`, `layout.h`, linker MEMORY maps, and `tools/layout.py`.
   [`tests/integration/test_layout_contract.py`](../tests/integration/test_layout_contract.py)
   checks `layout.h` against `layout.py`, `device.cmake` `STM32_*`, and
   `.ld` ORIGIN/LENGTH. Do not add another handwritten copy.
2. **Silicon vs product layout.** `FLASH_SIZE` / `SRAM_SIZE` are the part.
   `BL_SIZE`, footer, and boot-data region are bootloader product policy
   and may stay shared. Split `layout.h` only when a new part needs a
   different handoff (not a different 4 KB copy of the same policy).
3. **Do not** include `device.h` from `bootdata.h` or `crash_dump.h`;
   boot data only needs `layout.h`.
