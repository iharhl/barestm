#!/bin/sh

# Memory usage report for STM32 bare-metal ELF binaries.
#
# Parses arm-none-eabi-size -A, sums flash (isr_vector + text + data) and RAM
# (data + bss + noinit + heap + boot-data region), and prints against the
# caller's limits.
#
# .debug_* sections are host-only DWARF; they are not loadable and are not
# counted here. .heap is the NOLOAD region between .noinit and _estack (used
# when barestm::malloc is linked); it may be 0 for images without a heap.
#
# Usage: size_report.sh <elf> <partition_flash_max> <ram_max> <mcu_flash_max> <bootdata_size>

set -eu

if [ "$#" -ne 5 ]; then
    echo "Usage: size_report.sh <elf> <partition_flash_max> <ram_max> <mcu_flash_max> <bootdata_size>" >&2
    exit 1
fi

ELF="${1}"
PARTITION_FLASH_MAX="${2}"
RAM_MAX="${3}"
MCU_FLASH_MAX="${4}"
BOOTDATA_SIZE="${5}"

test -f "${ELF}" || { echo "Error: ${ELF}: not found" >&2; exit 1; }

echo

OUT=$(arm-none-eabi-size -A "${ELF}") || {
    echo "Error: arm-none-eabi-size failed on ${ELF}" >&2; exit 1; }
printf '%s\n' "${OUT}"

_sec() { printf '%s\n' "${OUT}" | awk -v s="$1" '$1 == s {print $2}'; }

TEXT=$(_sec ".text");       TEXT=${TEXT:-0}
DATA=$(_sec ".data");       DATA=${DATA:-0}
BSS=$(_sec ".bss");         BSS=${BSS:-0}
NOINIT=$(_sec ".noinit");   NOINIT=${NOINIT:-0}
HEAP=$(_sec ".heap");       HEAP=${HEAP:-0}
VECTOR=$(_sec ".isr_vector"); VECTOR=${VECTOR:-0}

FLASH=$((TEXT + DATA + VECTOR))
RAM=$((DATA + BSS + NOINIT + HEAP + BOOTDATA_SIZE))

_pct() {
    if [ "${2:-0}" -eq 0 ]; then echo "N/A"; return; fi
    awk "BEGIN { printf \"%.1f\", ${1} * 100 / ${2} }" < /dev/null
}

echo "================================================="
printf " %-18s %6d B / %6d B  %5s %%\n" \
    "Partition Flash:"    "${FLASH}" "${PARTITION_FLASH_MAX}" "$(_pct "${FLASH}" "${PARTITION_FLASH_MAX}")"
printf " %-18s %6d B / %6d B  %5s %%\n" \
    "Total MCU Flash:"    "${FLASH}" "${MCU_FLASH_MAX}"       "$(_pct "${FLASH}" "${MCU_FLASH_MAX}")"
printf " %-18s %6d B / %6d B  %5s %%\n" \
    "SRAM:"               "${RAM}"   "${RAM_MAX}"             "$(_pct "${RAM}" "${RAM_MAX}")"
echo "================================================="
echo "Note: .debug_* sections shown above are host-only DWARF metadata"
echo "      (not loadable, stripped from .bin/.hex) — not counted here."
echo "      SRAM includes .data + .bss + .noinit + .heap + boot-data region."
echo
