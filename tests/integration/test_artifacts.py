"""
Integration tests for the build artifacts.
"""

import re
import struct

import pytest
from intelhex import IntelHex
from tools import crc, footer
from tools.layout import *


FW_END = FW_BASE + FW_SIZE
SRAM_END = SRAM_BASE + SRAM_SIZE
VECTOR_COUNT = 16 + 32
VECTOR_TABLE_SIZE = VECTOR_COUNT * 4
C011_ZERO_IRQS = (1, 8, 15, 17, 18, 20, 24, 26, 29, 30, 31)


# ------------------------------------------------------------------------------
# Bootloader artifacts
# ------------------------------------------------------------------------------

def test_bootloader_fits_partition(bootloader_bin: bytes) -> None:
    assert len(bootloader_bin) <= BL_SIZE

def test_bootloader_padded_to_partition(
    bootloader_bin: bytes,
    bootloader_packaged: bytes,
) -> None:
    assert len(bootloader_packaged) == BL_SIZE
    assert bootloader_packaged[:len(bootloader_bin)] == bootloader_bin
    assert bootloader_packaged[len(bootloader_bin):] == b"\xFF" * (
        BL_SIZE - len(bootloader_bin))

def test_bootloader_hex_in_partition(bl_hex: IntelHex) -> None:
    assert bl_hex.addresses(), "bootloader.hex is empty"
    out_of_range = [a for a in bl_hex.addresses()
                    if not (BL_BASE <= a < BL_BASE + BL_SIZE)]
    assert not out_of_range, f"addresses outside partition: {out_of_range[:5]}"


# ------------------------------------------------------------------------------
# Firmware artifacts
# ------------------------------------------------------------------------------

def _footer_u32(bin_data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", bin_data, FW_IMAGE_MAX_SIZE + offset)[0]

def test_fw_total_size(fw_bin: bytes) -> None:
    assert len(fw_bin) == FW_SIZE

def test_footer_magic(fw_bin: bytes) -> None:
    assert _footer_u32(fw_bin, 0) == footer.FW_MAGIC

def test_footer_image_size_bounds(fw_bin: bytes) -> None:
    assert VECTOR_TABLE_SIZE + 2 <= _footer_u32(fw_bin, 4) <= FW_IMAGE_MAX_SIZE

def test_footer_padding(fw_bin: bytes) -> None:
    image_size = _footer_u32(fw_bin, 4)
    padding = fw_bin[image_size:FW_IMAGE_MAX_SIZE]
    assert padding == b"\xFF" * len(padding)

def test_footer_crc(fw_bin: bytes) -> None:
    image_size = _footer_u32(fw_bin, 4)
    image_crc = _footer_u32(fw_bin, 8)
    assert crc.crc32_stm32(fw_bin[:image_size]) == image_crc

def test_fw_hex_in_region(fw_hex: IntelHex) -> None:
    assert fw_hex.addresses(), "stub_fw.hex is empty"
    out_of_range = [a for a in fw_hex.addresses()
                    if not (FW_BASE <= a < FW_END)]
    assert not out_of_range, f"addresses outside firmware region: {out_of_range[:5]}"


# ------------------------------------------------------------------------------
# Consistency between hex & bin artifacts
# ------------------------------------------------------------------------------

def _mismatches(hexmap: IntelHex, bin_data: bytes, base: int) -> list[tuple]:
    return [
        (addr, hexmap[addr], bin_data[addr - base])
        for addr in hexmap.addresses()
        if hexmap[addr] != bin_data[addr - base]
    ]

def test_bootloader_hex_matches_bin(bl_hex: IntelHex, bootloader_bin: bytes) -> None:
    mismatches = _mismatches(bl_hex, bootloader_bin, BL_BASE)
    assert not mismatches, f"hex/bin differ at: {mismatches[:5]}"

def test_fw_hex_matches_bin(fw_hex: IntelHex, fw_bin: bytes) -> None:
    mismatches = _mismatches(fw_hex, fw_bin, FW_BASE)
    assert not mismatches, f"hex/bin differ at: {mismatches[:5]}"


def test_bootloader_packaged_hex_matches_bin(
    bl_packaged_hex: IntelHex,
    bootloader_packaged: bytes,
) -> None:
    assert bl_packaged_hex.addresses(), "bootloader_packaged.hex is empty"
    out_of_range = [a for a in bl_packaged_hex.addresses()
                    if not (BL_BASE <= a < BL_BASE + BL_SIZE)]
    assert not out_of_range, f"addresses outside partition: {out_of_range[:5]}"
    mismatches = _mismatches(bl_packaged_hex, bootloader_packaged, BL_BASE)
    assert not mismatches, f"packaged hex/bin differ at: {mismatches[:5]}"
    assert (BL_BASE + BL_SIZE - 1) in bl_packaged_hex.addresses()


def test_fw_packaged_hex_matches_bin(
    fw_packaged_hex: IntelHex,
    fw_bin: bytes,
) -> None:
    assert fw_packaged_hex.addresses(), "stub_fw_packaged.hex is empty"
    out_of_range = [a for a in fw_packaged_hex.addresses()
                    if not (FW_BASE <= a < FW_END)]
    assert not out_of_range, f"addresses outside firmware region: {out_of_range[:5]}"
    mismatches = _mismatches(fw_packaged_hex, fw_bin, FW_BASE)
    assert not mismatches, f"packaged hex/bin differ at: {mismatches[:5]}"
    missing_footer = [a for a in range(FW_FOOTER_BASE, FW_END)
                      if a not in fw_packaged_hex.addresses()]
    assert not missing_footer, f"footer missing from packaged hex: {missing_footer[:5]}"


# ------------------------------------------------------------------------------
# Vector table
# ------------------------------------------------------------------------------

def _read_u32(hexmap: IntelHex, addr: int) -> int:
    return struct.unpack("<I", hexmap.tobinarray(addr, addr + 3))[0]

def _assert_complete_vector_table(
    hexmap: IntelHex,
    base: int,
    end: int,
    name: str,
) -> None:
    words = [_read_u32(hexmap, base + offset)
             for offset in range(0, VECTOR_TABLE_SIZE, 4)]
    assert len(words) == VECTOR_COUNT
    assert CRASH_DUMP_END + FW_MIN_STACK_SIZE <= words[0] <= SRAM_END, (
        f"{name} MSP overlaps the crash-dump region or is outside SRAM")
    assert words[0] & 0x07 == 0, f"{name} MSP is not 8-byte aligned"
    reset_target = words[1] & ~1
    assert base + VECTOR_TABLE_SIZE <= reset_target, (
        f"{name} reset handler starts inside its vector table")
    assert reset_target + 2 <= end, (
        f"{name} reset handler lacks a complete Thumb instruction")
    assert words[1] & 0x01 == 1, f"{name} reset handler lacks Thumb bit"

    for index, handler in enumerate(words[2:], start=2):
        if handler == 0:
            continue
        target = handler & ~1
        assert handler & 0x01 == 1, (
            f"{name} vector {index} lacks the Thumb bit")
        assert base + VECTOR_TABLE_SIZE <= target, (
            f"{name} vector {index} starts inside its vector table")
        assert target + 2 <= end, (
            f"{name} vector {index} lacks a complete Thumb instruction")

    for irq in C011_ZERO_IRQS:
        assert words[16 + irq] == 0, (
            f"{name} IRQ{irq} slot must be zero on STM32C011F6")

def test_bootloader_vector_table_complete(bl_hex: IntelHex) -> None:
    _assert_complete_vector_table(
        bl_hex, BL_BASE, BL_BASE + BL_SIZE, "bootloader")

def test_fw_vector_table_complete(fw_hex: IntelHex, fw_bin: bytes) -> None:
    image_end = FW_BASE + _footer_u32(fw_bin, 4)
    _assert_complete_vector_table(fw_hex, FW_BASE, image_end, "firmware")


# ------------------------------------------------------------------------------
# SRAM crash-dump
# ------------------------------------------------------------------------------

def _mem_region(map_text: str, name: str) -> tuple[int, int]:
    for line in map_text.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[0] == name and parts[1].startswith("0x"):
            return int(parts[1], 16), int(parts[2], 16)
    raise AssertionError(f"memory region {name!r} not found in link map")

def _assert_dump_reserved(map_text: str) -> None:
    origin, length = _mem_region(map_text, "RAM")
    assert origin == CRASH_DUMP_END, (
        f"RAM origin 0x{origin:08X}, expected 0x{CRASH_DUMP_END:08X}")
    assert length == SRAM_SIZE - CRASH_DUMP_SIZE, (
        f"RAM length 0x{length:04X}, expected 0x{SRAM_SIZE - CRASH_DUMP_SIZE:04X}")

def test_bootloader_ram_reserves_dump_region(bootloader_map: str) -> None:
    _assert_dump_reserved(bootloader_map)

def test_fw_ram_reserves_dump_region(fw_map: str) -> None:
    _assert_dump_reserved(fw_map)


@pytest.mark.parametrize("section", [".data.data_vars", ".bss.bss_vars"])
def test_arrays_live_in_ram(fw_map: str, section: str) -> None:
    """Test mutable arrays in the stub fw are copied to RAM."""
    entries = re.findall(
        rf"^\s+{re.escape(section)}\s+(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)",
        fw_map,
        re.MULTILINE,
    )
    assert any(
        int(size, 16) == 8 * 4
        and CRASH_DUMP_END <= int(address, 16) <= SRAM_END - 8 * 4
        for address, size in entries
    ), f"CRT fixture {section} must retain eight words in RAM"


def _linked_symbol_addrs(map_text: str, name: str) -> list[int]:
    """Linked symbol addresses. Discarded sections stay at 0x00000000."""
    addrs: list[int] = []
    for line in map_text.splitlines():
        parts = line.split()
        if len(parts) == 2 and parts[0].startswith("0x") and parts[1] == name:
            addr = int(parts[0], 16)
            if addr != 0:
                addrs.append(addr)
    return addrs


def _assert_crash_dump_entry_linked(map_text: str) -> None:
    save = _linked_symbol_addrs(map_text, "crash_dump_save")
    assert save, "crash_dump_save was not linked"
    staged = _linked_symbol_addrs(map_text, "crash_dump_capture_staged")
    assert staged, "staged crash-dump finalizer was not linked"
    hardfault = _linked_symbol_addrs(map_text, "isr_hardfault")
    nmi = _linked_symbol_addrs(map_text, "isr_nmi")
    defaults = set(_linked_symbol_addrs(map_text, "isr_default"))
    assert hardfault and hardfault[0] not in defaults
    assert nmi and nmi[0] not in defaults


def test_bootloader_links_crash_dump_entry(bootloader_map: str) -> None:
    _assert_crash_dump_entry_linked(bootloader_map)


def test_fw_links_crash_dump_entry(fw_map: str) -> None:
    _assert_crash_dump_entry_linked(fw_map)


# ------------------------------------------------------------------------------
# RTT logging (for consumer)
# ------------------------------------------------------------------------------

@pytest.mark.parametrize("symbol", ["_SEGGER_RTT", "rtt_write_str"])
def test_consumer_retains_rtt(consumer_map: str, symbol: str) -> None:
    assert _linked_symbol_addrs(consumer_map, symbol), f"RTT consumer is missing {symbol}"
