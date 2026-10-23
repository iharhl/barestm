"""Validate layout.h, tools/layout.py, device.cmake STM32_*, and .ld MEMORY agree."""

import re
from pathlib import Path

from tests.helpers.c_constants import print_constants
from tools import layout as py_layout

REPO_ROOT = Path(__file__).resolve().parents[2]
DEVICE_DIR = REPO_ROOT / "device" / "stm32c011xx"
HELPER_SRC = (
    Path(__file__).resolve().parent / "helpers" / "print_layout_constants.c"
)
HELPER_INCLUDES = [
    DEVICE_DIR,
    REPO_ROOT / "drivers",
    REPO_ROOT / "bootloader",
    REPO_ROOT / "core",
    # Host stand-ins for the arch headers (cpu.h).
    REPO_ROOT / "tests" / "unit" / "stubs",
]

PY_VALUES = {
    "FLASH_BASE": py_layout.FLASH_BASE,
    "FLASH_SIZE": py_layout.FLASH_SIZE,
    "SRAM_BASE": py_layout.SRAM_BASE,
    "SRAM_SIZE": py_layout.SRAM_SIZE,
    "BL_BASE": py_layout.BL_BASE,
    "BL_SIZE": py_layout.BL_SIZE,
    "FW_BASE": py_layout.FW_BASE,
    "FW_SIZE": py_layout.FW_SIZE,
    "FW_FOOTER_SIZE": py_layout.FW_FOOTER_SIZE,
    "FW_FOOTER_BASE": py_layout.FW_FOOTER_BASE,
    "SRAM_END": py_layout.SRAM_END,
    "BOOTDATA_BASE": py_layout.BOOTDATA_BASE,
    "BOOTDATA_SIZE": py_layout.BOOTDATA_SIZE,
    "BOOTDATA_END": py_layout.BOOTDATA_END,
    "FW_MAGIC": py_layout.FW_MAGIC,
    "FW_MAGIC_SIZE": py_layout.FW_MAGIC_SIZE,
    "FW_START_PAGE": py_layout.FW_START_PAGE,
    "FLASH_PAGE_SIZE": py_layout.FLASH_PAGE_SIZE,
    "FLASH_PROGRAM_SIZE": py_layout.FLASH_PROGRAM_SIZE,
    "FLASH_ERASED_BYTE": py_layout.FLASH_ERASED_BYTE,
    "FW_IMAGE_MAX_SIZE": py_layout.FW_IMAGE_MAX_SIZE,
    "FW_MIN_STACK_SIZE": py_layout.FW_MIN_STACK_SIZE,
}

_CMAKE_SET = re.compile(
    r"set\((STM32_[A-Z_]+)\s+\"?(0x[0-9A-Fa-f]+|\d+)\"?"
)
_MEMORY = re.compile(
    r"(\w+)\s+\([^)]+\)\s*:\s*ORIGIN\s*=\s*(0x[0-9A-Fa-f]+)\s*,"
    r"\s*LENGTH\s*=\s*([^\n]+)"
)


def _cmake_stm32_values(text: str) -> dict[str, int]:
    out: dict[str, int] = {}
    for name, raw in _CMAKE_SET.findall(text):
        out[name] = int(raw, 0)
    return out


def _ld_length(expr: str) -> int:
    """Evaluate a small ORIGIN/LENGTH expression such as ``28K - 64``."""
    total = 0
    sign = 1
    for token in re.split(r"([+-])", expr.strip()):
        token = token.strip()
        if token == "":
            continue
        if token == "+":
            sign = 1
            continue
        if token == "-":
            sign = -1
            continue
        if token.endswith("K"):
            value = int(token[:-1]) * 1024
        else:
            value = int(token)
        total += sign * value
    return total


def _ld_memory(path: Path) -> dict[str, tuple[int, int]]:
    regions: dict[str, tuple[int, int]] = {}
    for name, origin, length in _MEMORY.findall(path.read_text()):
        regions[name] = (int(origin, 16), _ld_length(length))
    return regions


def test_layout_h_matches_python() -> None:
    # Read actual C macro values through a host helper instead of parsing headers.
    c_values = print_constants(HELPER_SRC, HELPER_INCLUDES)
    for name, py_val in PY_VALUES.items():
        assert c_values[name] == py_val, f"{name}: C={c_values[name]!r} py={py_val!r}"


def test_layout_matches_device_cmake() -> None:
    """
    Compare the values CMake uses to configure images with the firmware constants.
    """
    c_values = print_constants(HELPER_SRC, HELPER_INCLUDES)
    cmake = _cmake_stm32_values((DEVICE_DIR / "device.cmake").read_text())

    assert cmake["STM32_FLASH_BASE"] == c_values["FLASH_BASE"]
    assert cmake["STM32_FW_BASE"] == c_values["FW_BASE"]
    assert cmake["STM32_FLASH_SIZE"] == c_values["FLASH_SIZE"]
    assert cmake["STM32_RAM_SIZE"] == c_values["SRAM_SIZE"]
    assert cmake["STM32_BL_SIZE"] == c_values["BL_SIZE"]
    assert cmake["STM32_BOOTDATA_SIZE"] == c_values["BOOTDATA_SIZE"]


def test_layout_matches_linker_memory() -> None:
    # Derive usable RAM once, excluding the retained boot-data region.
    c_values = print_constants(HELPER_SRC, HELPER_INCLUDES)
    ram = (c_values["BOOTDATA_END"], c_values["SRAM_SIZE"] - c_values["BOOTDATA_SIZE"])

    # Handoff excludes bootloader/footer space; direct and bootloader use their slots.
    handoff = _ld_memory(DEVICE_DIR / "linker" / "handoff.ld")
    assert handoff["FLASH"] == (
        c_values["FW_BASE"],
        c_values["FW_SIZE"] - c_values["FW_FOOTER_SIZE"],
    )
    assert handoff["RAM"] == ram

    direct = _ld_memory(DEVICE_DIR / "linker" / "direct.ld")
    assert direct["FLASH"] == (c_values["FLASH_BASE"], c_values["FLASH_SIZE"])
    assert direct["RAM"] == ram

    bootloader = _ld_memory(DEVICE_DIR / "linker" / "bootloader.ld")
    assert bootloader["FLASH"] == (c_values["BL_BASE"], c_values["BL_SIZE"])
    assert bootloader["RAM"] == ram


def test_core_clock_cmake_matches_header_fallback() -> None:
    # CMake normally defines the clock; the header fallback must match that default.
    cmake = (DEVICE_DIR / "device.cmake").read_text()
    header = (DEVICE_DIR / "stm32c011xx.h").read_text()
    cmake_hz = int(
        re.search(r"set\(SYSTEM_CORE_CLOCK_HZ\s+(\d+)\s+CACHE", cmake).group(1)
    )
    hdr_hz = int(re.search(r"#define SYSTEM_CORE_CLOCK_HZ\s+(\d+)U", header).group(1))
    assert cmake_hz == hdr_hz
