"""device/stm32c011xx/layout.h constants must match tools/layout.py."""

from pathlib import Path

from tests.helpers.c_constants import print_constants
from tools import layout as py_layout

REPO_ROOT = Path(__file__).resolve().parents[2]
HELPER_SRC = (
    Path(__file__).resolve().parent / "helpers" / "print_layout_constants.c"
)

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
    "FW_FOOTER": py_layout.FW_FOOTER,
    "CRASH_DUMP_BASE": py_layout.CRASH_DUMP_BASE,
    "CRASH_DUMP_SIZE": py_layout.CRASH_DUMP_SIZE,
    "CRASH_DUMP_END": py_layout.CRASH_DUMP_END,
    "CRASH_DUMP_RAM_END": py_layout.CRASH_DUMP_RAM_END,
}


def test_layout_h_matches_python() -> None:
    c_values = print_constants(HELPER_SRC, [REPO_ROOT / "device" / "stm32c011xx"])
    for name, py_val in PY_VALUES.items():
        assert c_values[name] == py_val, f"{name}: C={c_values[name]!r} py={py_val!r}"
