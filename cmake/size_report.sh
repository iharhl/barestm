#!/bin/sh

# Memory usage report for STM32 bare-metal ELF binaries.
#
# Parses arm-none-eabi-size -A output, calculates total flash (text + data + vectors)
# and RAM (data + bss), and prints with both the bootloader-partition limit and
# the MCU-wide limit for context.
#
# Note: .debug_* sections carry DWARF metadata for the host debugger. They are
# never placed in a MEMORY region by the linker script, so they are not loadable
# and are stripped from the .bin/.hex. They count toward neither flash nor RAM.
#
# Usage: size_report.sh <elf> [boot_flash_max] [ram_max] [mcu_flash_max]

set -eu

ELF="${1}"
BOOT_FLASH_MAX="${2:-4096}"
# Physical 6 KB SRAM. The crash-dump (DUMP_RESERVE below) is counted as
# reserved usage, so the reported total matches RAM_SIZE.
RAM_MAX="${3:-6144}"
MCU_FLASH_MAX="${4:-32768}"

# Crash-dump region reserved at the bottom of SRAM.
DUMP_RESERVE=64

test -f "${ELF}" || { echo "Error: ${ELF}: not found" >&2; exit 1; }

echo

OUT=$(arm-none-eabi-size -A "${ELF}" | tee /dev/stderr) || {
    echo "Error: arm-none-eabi-size failed on ${ELF}" >&2; exit 1; }

# Read section sizes (POSIX awk).
_sec() { printf '%s\n' "${OUT}" | awk -v s="$1" '$1 == s {print $2}'; }

TEXT=$(_sec ".text");       TEXT=${TEXT:-0}
DATA=$(_sec ".data");       DATA=${DATA:-0}
BSS=$(_sec ".bss");         BSS=${BSS:-0}
VECTORS=$(_sec ".vectors"); VECTORS=${VECTORS:-0}

FLASH=$((TEXT + DATA + VECTORS))
RAM=$((DATA + BSS + DUMP_RESERVE))

# Floating-point percentage via awk (avoids integer truncation).
_pct() {
    if [ "${2:-0}" -eq 0 ]; then echo "N/A"; return; fi
    awk "BEGIN { printf \"%.1f\", ${1} * 100 / ${2} }" < /dev/null
}

echo "================================================="
printf " %-18s %6d B / %6d B  %5s %%\n" \
    "Bootloader Flash:"   "${FLASH}"       "${BOOT_FLASH_MAX}" "$(_pct "${FLASH}" "${BOOT_FLASH_MAX}")"
printf " %-18s %6d B / %6d B  %5s %%\n" \
    "Total MCU Flash:"    "${FLASH}"       "${MCU_FLASH_MAX}"  "$(_pct "${FLASH}" "${MCU_FLASH_MAX}")"
printf " %-18s %6d B / %6d B  %5s %%\n" \
    "SRAM:"               "${RAM}"         "${RAM_MAX}"        "$(_pct "${RAM}" "${RAM_MAX}")"
echo "================================================="
echo "Note: .debug_* sections shown above are host-only DWARF metadata"
echo "      (not loadable, stripped from .bin/.hex) — not counted here."
echo
