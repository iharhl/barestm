"""Shared assertions for repository firmware and standalone consumer artifacts."""

import re
import struct

from intelhex import IntelHex
from tests.integration.helpers.c_constants import layout_constants
from tools.layout import (
    BOOTDATA_END, BOOTDATA_SIZE, FW_IMAGE_MAX_SIZE, SRAM_END, SRAM_SIZE,
)

# STM32C011xx has 16 core vectors and 32 device IRQ slots, each one word wide.
VECTOR_COUNT = 16 + 32
VECTOR_TABLE_SIZE = VECTOR_COUNT * 4
# These IRQs are absent on C011; their vector entries must stay zero.
C011_ZERO_IRQS = (1, 8, 15, 17, 18, 20, 24, 26, 29, 30, 31)


def footer_u32(bin_data: bytes, offset: int) -> int:
    """Read a little-endian word at a byte offset within the fixed footer slot."""
    return struct.unpack_from("<I", bin_data, FW_IMAGE_MAX_SIZE + offset)[0]


def mismatches(hexmap: IntelHex, bin_data: bytes, base: int) -> list[tuple]:
    """Return (address, HEX byte, BIN byte) differences using the BIN load base."""
    return [
        (addr, hexmap[addr], bin_data[addr - base])
        for addr in hexmap.addresses()
        if hexmap[addr] != bin_data[addr - base]
    ]


def read_u32(hexmap: IntelHex, addr: int) -> int:
    """Read a little-endian 32-bit word at an absolute HEX address."""
    return struct.unpack("<I", hexmap.tobinarray(addr, addr + 3))[0]


def assert_complete_vector_table(
    hexmap: IntelHex,
    base: int,
    end: int,
    name: str,
) -> None:
    """Validate the STM32C011xx vector table in an image occupying [base, end)."""
    # Decode the whole table before checking the initial stack and reset entry.
    words = [read_u32(hexmap, base + offset)
             for offset in range(0, VECTOR_TABLE_SIZE, 4)]
    assert len(words) == VECTOR_COUNT
    min_stack = layout_constants()["FW_MIN_STACK_SIZE"]
    assert BOOTDATA_END + min_stack <= words[0] <= SRAM_END, (
        f"{name} MSP overlaps the boot-data region or is outside SRAM")
    assert words[0] & 0x07 == 0, f"{name} MSP is not 8-byte aligned"
    # Strip the Thumb bit to compare handler addresses with the code bounds.
    reset_target = words[1] & ~1
    assert base + VECTOR_TABLE_SIZE <= reset_target, (
        f"{name} reset handler starts inside its vector table")
    assert reset_target + 2 <= end, (
        f"{name} reset handler lacks a complete Thumb instruction")
    assert words[1] & 0x01 == 1, f"{name} reset handler lacks Thumb bit"

    # Every nonzero exception/IRQ entry must point at a complete Thumb instruction.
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

    # Reserved device IRQ slots are checked separately from valid handler entries.
    for irq in C011_ZERO_IRQS:
        assert words[16 + irq] == 0, (
            f"{name} IRQ{irq} slot must be zero on STM32C011F6")


def mem_region(map_text: str, name: str) -> tuple[int, int]:
    """Return a named linker MEMORY region's origin and length, or fail if absent."""
    for line in map_text.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[0] == name and parts[1].startswith("0x"):
            return int(parts[1], 16), int(parts[2], 16)
    raise AssertionError(f"memory region {name!r} not found in link map")


def assert_bootdata_reserved(map_text: str) -> None:
    """Check that linker RAM excludes the retained boot-data region."""
    origin, length = mem_region(map_text, "RAM")
    assert origin == BOOTDATA_END, (
        f"RAM origin 0x{origin:08X}, expected 0x{BOOTDATA_END:08X}")
    assert length == SRAM_SIZE - BOOTDATA_SIZE, (
        f"RAM length 0x{length:04X}, expected 0x{SRAM_SIZE - BOOTDATA_SIZE:04X}")


def linked_symbol_addrs(map_text: str, name: str) -> list[int]:
    """Return nonzero addresses for a symbol, ignoring discarded map entries."""
    addrs: list[int] = []
    for line in map_text.splitlines():
        parts = line.split()
        if len(parts) == 2 and parts[0].startswith("0x") and parts[1] == name:
            addr = int(parts[0], 16)
            # Discarded sections appear in the map at zero but are not in the ELF.
            if addr != 0:
                addrs.append(addr)
    return addrs


def input_section(map_text: str, name: str) -> tuple[int, int]:
    """
    Return the placed address and size of one input section, e.g. .bss.obj.

    Unlike linked_symbol_addrs, this also finds static objects and gives sizes:
    -fdata-sections puts each object in its own section, listed in the map as
    "<section> <address> <size> <object file>".
    """
    # Long names wrap, putting address and size on the next line, \s+ spans it.
    pattern = rf"^\s*{re.escape(name)}\s+(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)\s"
    matches = [(int(a, 16), int(b, 16))
               for a, b in re.findall(pattern, map_text, re.MULTILINE)]
    # Discarded sections appear in the map at zero; require exactly one placed copy.
    live = [(address, size) for address, size in matches if address != 0]
    assert len(live) == 1, (name, live)
    return live[0]


def assert_crash_dump_entry_linked(map_text: str) -> None:
    """Require crash capture code and fault handlers distinct from the default ISR."""
    # Check capture routines first, then check which handlers survived linking.
    save = linked_symbol_addrs(map_text, "crash_dump_save")
    assert save, "crash_dump_save was not linked"
    finish = linked_symbol_addrs(map_text, "crash_dump_finish")
    assert finish, "C half of crash_dump_save was not linked"
    # The public wrapper inlines into a crash_dump_save call.
    assert not linked_symbol_addrs(map_text, "crash_dump_capture"), (
        "crash_dump_capture was emitted out of line"
    )
    # crash_dump_save switches to this stack before running any C.
    assert linked_symbol_addrs(map_text, "crash_dump_stack"), (
        "crash_dump_stack was not linked"
    )
    # Both fault handlers must resolve separately from the generic default ISR.
    hardfault = linked_symbol_addrs(map_text, "isr_hardfault")
    nmi = linked_symbol_addrs(map_text, "isr_nmi")
    defaults = set(linked_symbol_addrs(map_text, "isr_default"))
    assert hardfault and hardfault[0] not in defaults
    assert nmi and nmi[0] not in defaults
