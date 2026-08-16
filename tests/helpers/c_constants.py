"""Compile a C printer and parse NAME=value lines."""

import subprocess
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]


def print_constants(src: Path, include_dirs: list[Path]) -> dict[str, int | str]:
    """
    Compile `src` with host gcc and parse stdout as NAME=value lines.
    Integer values stay ints; anything else is kept as a string.
    """
    out_dir = REPO_ROOT / "build" / "integration"
    out_dir.mkdir(parents=True, exist_ok=True)
    helper_bin = out_dir / src.stem

    cmd: list[str] = ["gcc", "-std=c11", "-Wall", "-Wextra"]
    for inc in include_dirs:
        cmd.extend(["-I", str(inc)])
    cmd.extend([str(src), "-o", str(helper_bin)])

    subprocess.check_call(cmd, cwd=REPO_ROOT)
    out = subprocess.check_output([str(helper_bin)], text=True, cwd=REPO_ROOT)

    values: dict[str, int | str] = {}
    for line in out.splitlines():
        name, val = line.strip().split("=", 1)
        try:
            values[name] = int(val)
        except ValueError:
            values[name] = val
    return values
