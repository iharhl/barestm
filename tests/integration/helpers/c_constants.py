"""Compile the C constant printer and parse its NAME=value lines."""

import functools
import subprocess
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[3]
HELPER_SRC = Path(__file__).resolve().parent / "print_constants.c"
HELPER_INCLUDES = [
    REPO_ROOT / "device" / "stm32c011xx",
    REPO_ROOT / "bootloader",
    REPO_ROOT / "core",
    # Host stand-ins for the arch headers; must precede the arch dir.
    REPO_ROOT / "tests" / "unit" / "stubs",
    # scs.h (register map only, no asm).
    REPO_ROOT / "device" / "arch" / "armv6m",
]


@functools.cache
def c_constants() -> dict[str, int]:
    """
    Layout, image-check and IAP constants from the firmware headers.
    Compiled with host gcc and run once per session.
    """
    out_dir = REPO_ROOT / "build" / "integration"
    out_dir.mkdir(parents=True, exist_ok=True)
    helper_bin = out_dir / HELPER_SRC.stem

    cmd: list[str] = ["gcc", "-std=c11", "-Wall", "-Wextra"]
    for inc in HELPER_INCLUDES:
        cmd.extend(["-I", str(inc)])
    cmd.extend([str(HELPER_SRC), "-o", str(helper_bin)])

    subprocess.check_call(cmd, cwd=REPO_ROOT)
    out = subprocess.check_output([str(helper_bin)], text=True, cwd=REPO_ROOT)

    values: dict[str, int] = {}
    for line in out.splitlines():
        name, val = line.strip().split("=", 1)
        values[name] = int(val)
    return values
