"""Validate artifact contracts for independently configured consumer examples."""

from pathlib import Path
import struct

import pytest
from intelhex import IntelHex
from tools.layout import (
    BL_SIZE, FLASH_BASE, FLASH_SIZE, FW_BASE, FW_SIZE, FW_IMAGE_MAX_SIZE, FW_MAGIC,
)
from tools import crc
from tests.integration.helpers import artifacts


def test_example_image(
    example_build_dir: Path, example_name: str, target_name: str,
) -> None:
    """Check the raw example image, vector table, and linker memory boundaries."""
    # Handoff leaves space for the bootloader and footer. Direct images use full flash.
    base = FW_BASE if example_name == "handoff" else FLASH_BASE
    length = FW_IMAGE_MAX_SIZE if example_name == "handoff" else FLASH_SIZE
    # Read the generated payload and the HEX/map views of the same linked image.
    raw = (example_build_dir / f"{target_name}.bin").read_bytes()
    hexmap = IntelHex(str(example_build_dir / f"{target_name}.hex"))
    linkmap = (example_build_dir / f"{target_name}.map").read_text()

    # First check file presence, payload bounds, and agreement between HEX and BIN.
    assert (example_build_dir / f"{target_name}.elf").is_file()
    assert 0 < len(raw) <= length
    assert hexmap.addresses()
    assert all(base <= address < base + len(raw) for address in hexmap.addresses())
    assert not artifacts.mismatches(hexmap, raw, base)
    # Then validate reset/IRQ entries, the reserved boot-data RAM, and handlers.
    artifacts.assert_complete_vector_table(hexmap, base, base + len(raw), target_name)
    artifacts.assert_bootdata_reserved(linkmap)
    artifacts.assert_crash_dump_entry_linked(linkmap)
    assert artifacts.mem_region(linkmap, "FLASH") == (base, length)


# Map each demo to symbols that should survive linker garbage collection.
REQUIRED_SYMBOLS = {
    "direct_fw": ("application_started",),
    "malloc": ("malloc", "calloc", "realloc", "free"),
    "custom_fw": ("usart_console_init", "usart_write_str", "usart_write_hex32"),
    "rtos_preempt": ("rtos_init", "rtos_start", "isr_pendsv", "isr_systick", "isr_exti0_1"),
    "log_rtt": ("_SEGGER_RTT", "log_rtt_write_str", "__aeabi_uidiv"),
    "handoff": ("application_started", "usart_console_init"),
    "crc": ("crc_calculate", "rcc_enable_crc_clock", "crc_status"),
}


def test_example_retains_features(
    example_build_dir: Path, example_name: str, target_name: str,
) -> None:
    """Require demo symbols and exclude unselected allocator/kernel code."""
    linkmap = (example_build_dir / f"{target_name}.map").read_text()
    # The watchdog directory has two targets, each using a different driver prefix.
    if example_name == "watchdog":
        prefix = target_name.removesuffix("_fw")
        symbols = (f"{prefix}_start", f"{prefix}_feed", "bootdata_reset_cause")
        # EWI: strong WWDG handler that feeds, calls the hook, then captures.
        if prefix == "wwdg":
            symbols += ("wwdg_ewi_cb",)
            defaults = set(artifacts.linked_symbol_addrs(linkmap, "isr_default"))
            isr = artifacts.linked_symbol_addrs(linkmap, "isr_wwdg")
            assert isr and isr[0] not in defaults
    else:
        symbols = REQUIRED_SYMBOLS[example_name]
    # Check linked symbol addresses rather than names in discarded map sections.
    for symbol in symbols:
        assert artifacts.linked_symbol_addrs(linkmap, symbol), (
            f"{target_name} is missing {symbol}"
        )
    # Unrelated examples should not pull in allocator or scheduler code.
    if example_name != "malloc":
        assert not artifacts.linked_symbol_addrs(linkmap, "malloc")
    if example_name != "rtos_preempt":
        assert not artifacts.linked_symbol_addrs(linkmap, "rtos_start")


def test_rtos_static_footprint(
    example_build_dir: Path, example_name: str, target_name: str,
) -> None:
    """Require the compact ARM layouts and task descriptors stored in flash."""
    if example_name != "rtos_preempt":
        pytest.skip("RTOS-specific allocation contract")
    linkmap = (example_build_dir / f"{target_name}.map").read_text()

    def section(name: str) -> tuple[int, int]:
        return artifacts.input_section(linkmap, name)

    hard_tcb, hard_size = section(".bss.hard_tcb")
    bg_tcb, bg_size = section(".bss.bg_tcb")
    assert hard_size == bg_size == section(".bss.s_idle_tcb")[1] == 36  # TCB = 36 B
    assert section(".bss.irq_sem")[1] == 8  # count + wait_head
    assert section(".bss.shared_mutex")[1] == 12  # two uint8_t (padded) + two pointers
    assert section(".bss.s_idle_stack")[1] == 128

    # The const task table must be placed in flash.
    table, size = section(".rodata.tasks")
    assert FLASH_BASE <= table < FLASH_BASE + FLASH_SIZE
    assert size == 2 * 24  # two rtos_task_config_t entries

    # Decode the table from the raw image; .bin offset 0 is FLASH_BASE.
    raw = (example_build_dir / f"{target_name}.bin").read_bytes()
    for index, (tcb, priority) in enumerate(((hard_tcb, 0), (bg_tcb, 5))):
        # rtos_task_config_t: tcb, fn, arg, stack, stack_bytes, prio + 3 pad bytes.
        entry = struct.unpack_from("<IIIIIB3x", raw, table - FLASH_BASE + index * 24)
        assert entry[0] == tcb  # points at the TCB found in .bss above
        assert entry[1] & 1 == 1  # task entry must have the Thumb bit
        assert entry[2] == 0  # demo arguments
        assert entry[4] == 384  # uint32_t[96] task stacks
        assert entry[5] == priority

    # The demo starts, feeds and overrides the watchdog handler, so these must be in.
    for symbol in ("rtos_wdg_start", "rtos_wdg_feed", "rtos_wdg_expired_cb"):
        assert artifacts.linked_symbol_addrs(linkmap, symbol)


def test_handoff_packaging(
    handoff_build_dir: Path, request: pytest.FixtureRequest,
) -> None:
    """Validate both packaged handoff images and any required IAP entry points."""
    example_build_dir = handoff_build_dir
    target_name = "handoff_fw"
    raw = (example_build_dir / f"{target_name}.bin").read_bytes()
    packaged = (example_build_dir / f"{target_name}_packaged.bin").read_bytes()
    hexmap = IntelHex(str(example_build_dir / f"{target_name}_packaged.hex"))
    # Check the application's slot size, payload, erased padding, and CRC footer.
    assert len(packaged) == FW_SIZE
    assert artifacts.footer_u32(packaged, 0) == FW_MAGIC
    assert artifacts.footer_u32(packaged, 4) == len(raw)
    assert packaged[:len(raw)] == raw
    assert packaged[len(raw):FW_IMAGE_MAX_SIZE] == b"\xFF" * (
        FW_IMAGE_MAX_SIZE - len(raw)
    )
    assert artifacts.footer_u32(packaged, 8) == crc.crc32_stm32(raw)
    # The packaged HEX must cover exactly the same bytes at the application address.
    assert hexmap.minaddr() == FW_BASE
    assert hexmap.maxaddr() == FW_BASE + FW_SIZE - 1
    assert hexmap.tobinstr(start=FW_BASE, size=FW_SIZE) == packaged

    # FetchContent puts the bootloader under barestm; it is padded without a footer.
    bl_dir = example_build_dir / "barestm/bootloader"
    bootloader = (bl_dir / "bootloader.bin").read_bytes()
    bl_packaged = (bl_dir / "bootloader_packaged.bin").read_bytes()
    assert 0 < len(bootloader) <= BL_SIZE
    assert bl_packaged == bootloader + b"\xFF" * (BL_SIZE - len(bootloader))
    bl_hex = IntelHex(str(bl_dir / "bootloader_packaged.hex"))
    assert bl_hex.minaddr() == FLASH_BASE
    assert bl_hex.maxaddr() == FLASH_BASE + BL_SIZE - 1
    assert bl_hex.tobinstr(start=FLASH_BASE, size=BL_SIZE) == bl_packaged
    # Padding must not make a vector pointing outside the actual code look valid.
    artifacts.assert_complete_vector_table(
        bl_hex, FLASH_BASE, FLASH_BASE + len(bootloader), "bootloader"
    )
    bl_map = (bl_dir / "bootloader.map").read_text()
    artifacts.assert_bootdata_reserved(bl_map)
    artifacts.assert_crash_dump_entry_linked(bl_map)
    # IAP requires both the firmware trigger and bootloader update listener.
    if request.config.getoption("--expect-iap"):
        fw_map = (example_build_dir / f"{target_name}.map").read_text()
        assert artifacts.linked_symbol_addrs(fw_map, "bootdata_iap_enter")
        assert artifacts.linked_symbol_addrs(fw_map, "request_update")
        assert artifacts.linked_symbol_addrs(bl_map, "iap_listen")
