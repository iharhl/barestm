"""
Validate prebuilt repository bootloader and stub firmware artifacts.
"""

import re

import pytest
from intelhex import IntelHex
from tools import crc, footer
from tools.layout import *
from tests.integration.helpers import artifacts


FW_END = FW_BASE + FW_SIZE
SRAM_END = SRAM_BASE + SRAM_SIZE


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
    out_of_range = [addr for addr in bl_hex.addresses()
                    if not (BL_BASE <= addr < BL_BASE + BL_SIZE)]
    assert not out_of_range, f"addresses outside partition: {out_of_range[:5]}"


# ------------------------------------------------------------------------------
# Firmware artifacts
# ------------------------------------------------------------------------------


def test_fw_total_size(fw_bin: bytes) -> None:
    assert len(fw_bin) == FW_SIZE

def test_footer_magic(fw_bin: bytes) -> None:
    assert artifacts.footer_u32(fw_bin, 0) == footer.FW_MAGIC

def test_footer_image_size_bounds(fw_bin: bytes) -> None:
    """At the very least, an image needs vector table and one complete instruction."""
    assert (
        artifacts.VECTOR_TABLE_SIZE + 2
        <= artifacts.footer_u32(fw_bin, 4)
        <= FW_IMAGE_MAX_SIZE
    )

def test_footer_padding(fw_bin: bytes) -> None:
    """The footer records payload length; bytes between it and the footer stay erased."""
    image_size = artifacts.footer_u32(fw_bin, 4)
    padding = fw_bin[image_size:FW_IMAGE_MAX_SIZE]
    assert padding == b"\xFF" * len(padding)

def test_footer_crc(fw_bin: bytes) -> None:
    image_size = artifacts.footer_u32(fw_bin, 4)
    image_crc = artifacts.footer_u32(fw_bin, 8)
    assert crc.crc32_stm32(fw_bin[:image_size]) == image_crc

def test_fw_hex_in_region(fw_hex: IntelHex) -> None:
    assert fw_hex.addresses(), "stub_fw.hex is empty"
    out_of_range = [a for a in fw_hex.addresses()
                    if not (FW_BASE <= a < FW_END)]
    assert not out_of_range, f"addresses outside firmware region: {out_of_range[:5]}"


# ------------------------------------------------------------------------------
# Consistency between hex & bin artifacts
# ------------------------------------------------------------------------------


def test_bootloader_hex_matches_bin(bl_hex: IntelHex, bootloader_bin: bytes) -> None:
    mismatches = artifacts.mismatches(bl_hex, bootloader_bin, BL_BASE)
    assert not mismatches, f"hex/bin differ at: {mismatches[:5]}"

def test_fw_hex_matches_bin(fw_hex: IntelHex, fw_bin: bytes) -> None:
    mismatches = artifacts.mismatches(fw_hex, fw_bin, FW_BASE)
    assert not mismatches, f"hex/bin differ at: {mismatches[:5]}"

def test_bootloader_packaged_hex_matches_bin(
    bl_packaged_hex: IntelHex,
    bootloader_packaged: bytes,
) -> None:
    assert bl_packaged_hex.addresses(), "bootloader_packaged.hex is empty"
    out_of_range = [addr for addr in bl_packaged_hex.addresses()
                    if not (BL_BASE <= addr < BL_BASE + BL_SIZE)]
    assert not out_of_range, f"addresses outside partition: {out_of_range[:5]}"
    mismatches = artifacts.mismatches(bl_packaged_hex, bootloader_packaged, BL_BASE)
    assert not mismatches, f"packaged hex/bin differ at: {mismatches[:5]}"
    # A matching payload alone is insufficient: HEX must include the padded slot end.
    assert (BL_BASE + BL_SIZE - 1) in bl_packaged_hex.addresses()

def test_fw_packaged_hex_matches_bin(
    fw_packaged_hex: IntelHex,
    fw_bin: bytes,
) -> None:
    assert fw_packaged_hex.addresses(), "stub_fw_packaged.hex is empty"
    out_of_range = [addr for addr in fw_packaged_hex.addresses()
                    if not (FW_BASE <= addr < FW_END)]
    assert not out_of_range, f"addresses outside firmware region: {out_of_range[:5]}"
    mismatches = artifacts.mismatches(fw_packaged_hex, fw_bin, FW_BASE)
    assert not mismatches, f"packaged hex/bin differ at: {mismatches[:5]}"
    missing_footer = [addr for addr in range(FW_FOOTER_BASE, FW_END)
                      if addr not in fw_packaged_hex.addresses()]
    assert not missing_footer, f"footer missing from packaged hex: {missing_footer[:5]}"


# ------------------------------------------------------------------------------
# Vector table
# ------------------------------------------------------------------------------


def test_bootloader_vector_table_complete(bl_hex: IntelHex) -> None:
    artifacts.assert_complete_vector_table(
        bl_hex, BL_BASE, BL_BASE + BL_SIZE, "bootloader")

def test_fw_vector_table_complete(fw_hex: IntelHex, fw_bin: bytes) -> None:
    image_end = FW_BASE + artifacts.footer_u32(fw_bin, 4)
    artifacts.assert_complete_vector_table(fw_hex, FW_BASE, image_end, "firmware")


# ------------------------------------------------------------------------------
# SRAM crash-dump
# ------------------------------------------------------------------------------


def test_bootloader_ram_reserves_dump_region(bootloader_map: str) -> None:
    artifacts.assert_dump_reserved(bootloader_map)

def test_fw_ram_reserves_dump_region(fw_map: str) -> None:
    artifacts.assert_dump_reserved(fw_map)

@pytest.mark.parametrize("section", [".data.data_vars", ".bss.bss_vars"])
def test_arrays_live_in_ram(fw_map: str, section: str) -> None:
    """Check that the stub's mutable array fixtures occupy complete RAM sections."""
    # Find section addresses/sizes, then require all eight words inside usable RAM.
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

def test_bootloader_links_crash_dump_entry(bootloader_map: str) -> None:
    artifacts.assert_crash_dump_entry_linked(bootloader_map)

def test_fw_links_crash_dump_entry(fw_map: str) -> None:
    artifacts.assert_crash_dump_entry_linked(fw_map)
