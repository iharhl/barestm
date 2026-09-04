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
     `STM32_RAM_SIZE`, `STM32_BL_SIZE`, `STM32_DUMP_RESERVE`
   - `SYSTEM_CORE_CLOCK_HZ`
   - `barestm::compile_options`
4. Headers:
   - `device.h` - includes `layout.h` + the register map; defines
     `STM32_VECTOR_COUNT` / `STM32_VECTOR_TABLE_SIZE` (must match
     `SIZEOF(.isr_vector)` in `linker/ivt.ld`)
   - `layout.h` - flash/RAM/bootloader/footer/crash-dump constants
   - register map (whatever the drivers need)
5. `vectors.c` - weak IRQ aliases and the `.isr_vector` table. Unused
   slots that the RM marks as reserved should be hard-zero.
6. Linker:
   - `linker/handoff.ld` / `linker/direct.ld` - MEMORY only, then
     `INCLUDE sections.ld` and `INCLUDE ivt.ld`
   - `linker/ivt.ld` — VTOR alignment and `SIZEOF(.isr_vector)`
7. Console UART pins stay in `usart_console_init` (C011: PA0/PA1), not in
   the register map. If the USART programming model differs, add
   `drivers/<family>/` and select it from the pack; do not share C0
   `usart.c`.
8. Footer magic in `bootloader/fw_footer.h` / `tools/footer.py` if IAP
   must reject images built for a different part.
9. If FLASH/RCC differ from C0, add `drivers/<family>/` and select it
   from the device pack. C0 drivers stay as they are for C011.
10. Host tests: point `DEVICE_DIR` at the new pack (or parameterize it).
    Integration tests that encode reserved IRQ holes stay next to that
    pack's facts.
11. If `STM32_CPU` is not `cortex-m0plus`, add a matching `rtos_port_<cpu>.c`
    and a branch in [`rtos/CMakeLists.txt`](../rtos/CMakeLists.txt).

Core files (`isr_reset`, CRT, crash dump, malloc, `sections.ld`) should
not name a part. The pack implements a core interface (`ivt_entry_t` stays
in `startup.h`; vector count and the IRQ table live in the pack).
Cortex-M3/M4 also need a wider NVIC loop in `fw_jump.c`. A v7-M / v8-M
Mainline pack must define `SCB_CFSR`, `SCB_HFSR`, `SCB_MMFAR`, and
`SCB_BFAR`; capture already reads them under the arch `#if`.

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
   `BL_SIZE`, footer, and crash-dump reserve are bootloader product policy
   and may stay shared. Split `layout.h` only when a new part needs a
   different handoff (not a different 4 KB copy of the same policy).
3. **Footer magic in the pack.** Move `FW_MAGIC` out of
   `bootloader/fw_footer.h` into the device pack (and keep the C/Python
   contract). A pack that forgets to change `"C011"` will accept foreign
   images. Do not compare the magic integer to the CMake `STM32_DEVICE`
   string.
4. **Host tests.** Parameterize `DEVICE_DIR` in `tests/CMakeLists.txt` and
   the pytest helpers that hardcode `device/stm32c011xx`. Reserved-IRQ
   checks stay pack-specific. The ARM tree is already selected by
   `STM32_DEVICE`; the host tree is not.
5. **Do not** move `ivt_entry_t` into the pack, include `device.h` from
   `crash_dump.h` (crash dump only needs `layout.h`), or share FLASH/RCC
   driver sources across families whose reference manuals disagree.
