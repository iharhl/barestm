# Adding a device pack

Only `device/stm32c011xx/` exists today. A second STM32 part is a new
directory plus CMake registration - not a portable HAL. FLASH, RCC, and
USART register layouts diverge across families; do not share those `.c`
files with an F4/G0 pack unless the reference manual matches.

## Checklist

1. Create `device/<part>/` (example name: `stm32g031xx`).
2. Add to `_STM32_KNOWN_DEVICES` in the root `CMakeLists.txt`.
3. `device.cmake` must set:
   - `STM32_DEVICE_DIR`, `STM32_DEVICE_LINKER_DIR`
   - `STM32_CPU` (e.g. `cortex-m0plus`)
   - `STM32_JLINK_DEVICE`
   - `STM32_FLASH_BASE`, `STM32_FW_BASE`, `STM32_FLASH_SIZE`,
     `STM32_RAM_SIZE`, `STM32_BL_SIZE`, `STM32_BOOTDATA_SIZE`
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
    - register map (whatever the drivers need), plus the reset-cause
      mapping read by `bootdata_init()`:
      `RESET_FLAGS_REG`, `RESET_FLAGS_RMVF` and one `RESET_FLAG_<cause>`
      per `RESET_CAUSE_*` bit (`0U` when the part cannot report it)
5. `vectors.c` - the `.isr_vector` table, a weak `isr_default` that calls
   `crash_dump_save(0, 0U, cpu_get_ipsr(), 0U)`, and weak `isr_default`
   aliases for SVCall, PendSV, SysTick and every device IRQ. Unused slots that the RM
   marks as reserved should be hard-zero.
6. Linker:
   - `linker/handoff.ld` / `linker/direct.ld` / `linker/bootloader.ld` -
     MEMORY only, then `INCLUDE sections.ld` and `INCLUDE ivt.ld`
   - `linker/ivt.ld` — VTOR alignment and `SIZEOF(.isr_vector)`
7. Console UART pins stay in `usart_console_init` (C011: PA0/PA1), not in
   the register map. If the USART programming model differs, add
   `drivers/<family>/` and select it from the pack; do not share C0
   `usart.c`.
8. `layout.h` / `tools/layout.py` must set `FW_MAGIC` for this part.
   IAP rejects images whose footer magic does not match.
9. If FLASH/RCC differ from C0, add `drivers/<family>/` and select it
   from the device pack. C0 drivers stay as they are for C011. The flash
   driver implements `flash_program()` for the pack's
   `FLASH_PROGRAM_SIZE` (C0: 64-bit words, G0/L4: double words, F1:
   halfwords); the shared bootloader (`fw_iap.c`) reads and programs
   exactly one granule per call and is granule-agnostic.
10. Host tests: point `DEVICE_DIR` at the new pack (or parameterize it).
    Integration tests that encode reserved IRQ holes stay next to that
    pack's facts.
11. If `STM32_CPU` is not `cortex-m0plus`, add a matching
    `rtos_port_<cpu>.c` / `rtos_switch_<cpu>.S` and a branch in
    [`rtos/CMakeLists.txt`](../rtos/CMakeLists.txt).
12. If the core is not ARMv6-M, add `device/arch/<arch>/` with the same files as
    [`device/arch/armv6m/`](../device/arch/armv6m/): `arch.cmake`, `cpu.h`,
    `interrupts.h`, `exc_isr.h`, `exc_entry.S`, `enter_image.S`. The crash
    record offsets come from `crash_dump.h`, which is assembler-safe.

Core and service files (`isr_reset`, CRT, crash dump, malloc, `sections.ld`)
should not name a part. The pack implements a core interface (`ivt_entry_t` stays
in `startup.h`; vector count and the IRQ table live in the pack).
`fw_jump()` clears NVIC from `STM32_IRQ_COUNT`; the pack's register map
must expose `NVIC_ICER` / `NVIC_ICPR` as indexable, contiguous 32-bit
word arrays covering that many interrupts (ARMv6-M: 1 word; v7-M:
8 words, contiguous ICER0-7 / ICPR0-7). A v7-M / v8-M Mainline
pack must add FPU / BASEPRI / MPU teardown in `fw_jump.c` (CMake refuses
`STM32_CPU` other than `cortex-m0plus` until those extras exist) and
define `SCB_CFSR`, `SCB_HFSR`, `SCB_MMFAR`, and `SCB_BFAR`; capture
already reads them under the arch `#if`.

Improvement: update `system_halt()` to trigger `bkpt` if adding v7-M / v8-M
Mainline (these have software-visible DHCSR); ARMv6-M and v8-M Baseline
stay `wfi` only.

## When adding another MCU

Do these before treating a second pack as done. They are unnecessary while
only C011 exists.

1. **One source for partition numbers.** Flash/RAM/BL/dump sizes are copied
   in `device.cmake`, `layout.h`, linker MEMORY maps, and `tools/layout.py`.
   [`tests/integration/test_layout_contract.py`](../tests/integration/test_layout_contract.py)
   checks `layout.h` against `layout.py`, `device.cmake` `STM32_*`, and
   `.ld` ORIGIN/LENGTH. Do not add another handwritten copy.
2. **Silicon vs product layout.** `FLASH_SIZE` / `SRAM_SIZE` are the part.
   `BL_SIZE`, footer, and boot-data region are bootloader product policy
   and may stay shared. Split `layout.h` only when a new part needs a
   different handoff (not a different 4 KB copy of the same policy).
3. **Footer magic in the pack.** `FW_MAGIC` lives in `layout.h` /
   `tools/layout.py`. A pack that reuses `"C011"` will accept C011
   images. Do not compare the magic integer to the CMake `STM32_DEVICE`
   string.
4. **Host tests.** Parameterize `DEVICE_DIR` in `tests/CMakeLists.txt` and
   the pytest helpers that hardcode `device/stm32c011xx`. Reserved-IRQ
   checks stay pack-specific. The ARM tree is already selected by
   `STM32_DEVICE`; the host tree is not.
5. **Do not** move `ivt_entry_t` into the pack, include `device.h` from
   `bootdata.h` or `crash_dump.h` (boot data only needs `layout.h`), or share FLASH/RCC
   driver sources across families whose reference manuals disagree.
