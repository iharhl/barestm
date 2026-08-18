"""
Shared fixtures for the build-artifact integration tests.
"""

from pathlib import Path

import pytest
from intelhex import IntelHex


def pytest_addoption(parser: pytest.Parser) -> None:
    parser.addoption(
        "--arm-build-dir",
        required=True,
        help="ARM CMake binary directory (e.g. build/debug or build/debug-diag)",
    )


@pytest.fixture(scope="session")
def arm_build_dir(request: pytest.FixtureRequest) -> Path:
    val = request.config.getoption("--arm-build-dir")
    assert isinstance(val, str)
    return Path(val)


@pytest.fixture(scope="session")
def bootloader_bin(arm_build_dir: Path) -> bytes:
    return (arm_build_dir / "bootloader" / "bootloader.bin").read_bytes()


@pytest.fixture(scope="session")
def bootloader_packaged(arm_build_dir: Path) -> bytes:
    return (arm_build_dir / "bootloader" / "bootloader_packaged.bin").read_bytes()


@pytest.fixture(scope="session")
def fw_bin(arm_build_dir: Path) -> bytes:
    return (arm_build_dir / "tests" / "stub_fw" / "stub_fw_packaged.bin").read_bytes()


@pytest.fixture(scope="session")
def bl_hex(arm_build_dir: Path) -> IntelHex:
    return IntelHex(str(arm_build_dir / "bootloader" / "bootloader.hex"))


@pytest.fixture(scope="session")
def fw_hex(arm_build_dir: Path) -> IntelHex:
    return IntelHex(str(arm_build_dir / "tests" / "stub_fw" / "stub_fw.hex"))


@pytest.fixture(scope="session")
def bl_packaged_hex(arm_build_dir: Path) -> IntelHex:
    return IntelHex(str(arm_build_dir / "bootloader" / "bootloader_packaged.hex"))


@pytest.fixture(scope="session")
def fw_packaged_hex(arm_build_dir: Path) -> IntelHex:
    return IntelHex(str(arm_build_dir / "tests" / "stub_fw" / "stub_fw_packaged.hex"))


@pytest.fixture(scope="session")
def bootloader_map(arm_build_dir: Path) -> str:
    return (arm_build_dir / "bootloader" / "bootloader.map").read_text()


@pytest.fixture(scope="session")
def fw_map(arm_build_dir: Path) -> str:
    return (arm_build_dir / "tests" / "stub_fw" / "stub_fw.map").read_text()
