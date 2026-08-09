"""common/layout.h constants must match tools/layout.py."""

import subprocess
from pathlib import Path

from tools import layout as py_layout

REPO_ROOT = Path(__file__).resolve().parents[2]
HELPER_SRC = (
    Path(__file__).resolve().parent / "helpers" / "print_layout_constants.c"
)
COMMON_INC = REPO_ROOT / "common"

PY_VALUES = {
    "FLASH_BASE": py_layout.FLASH_BASE,
    "FLASH_SIZE": py_layout.FLASH_SIZE,
    "SRAM_BASE": py_layout.RAM_BASE,
    "SRAM_SIZE": py_layout.RAM_SIZE,
    "BL_BASE": py_layout.BL_BASE,
    "BL_SIZE": py_layout.BL_SIZE,
    "FW_BASE": py_layout.FW_BASE,
    "FW_SIZE": py_layout.FW_SIZE,
    "FW_FOOTER_SIZE": py_layout.FOOTER_SIZE,
    "FW_FOOTER": py_layout.FW_FOOTER,
    "CRASH_DUMP_BASE": py_layout.DUMP_BASE,
    "CRASH_DUMP_SIZE": py_layout.DUMP_SIZE,
    "CRASH_DUMP_END": py_layout.DUMP_BASE + py_layout.DUMP_SIZE,
    "CRASH_DUMP_RAM_END": py_layout.RAM_BASE + py_layout.RAM_SIZE,
}


def _c_layout_values() -> dict[str, int]:
    """
    Compile and run helpers/print_layout_constants.c;
    then parse NAME=value lines.
    """
    out_dir = REPO_ROOT / "build" / "integration"
    out_dir.mkdir(parents=True, exist_ok=True)
    helper_bin = out_dir / "print_layout_constants"
    subprocess.check_call(
        [
            "gcc",
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-I",
            str(COMMON_INC),
            str(HELPER_SRC),
            "-o",
            str(helper_bin),
        ],
        cwd=REPO_ROOT,
    )
    out = subprocess.check_output([str(helper_bin)], text=True, cwd=REPO_ROOT)
    values: dict[str, int] = {}
    for line in out.splitlines():
        name, val = line.strip().split("=", 1)
        values[name] = int(val)
    return values


def test_layout_h_matches_python() -> None:
    c_values = _c_layout_values()
    for name, py_val in PY_VALUES.items():
        assert c_values[name] == py_val, f"{name}: C={c_values[name]!r} py={py_val!r}"
