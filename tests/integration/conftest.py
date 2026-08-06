"""
Shared fixtures for the build-artifact integration tests.

Ran via CTest in the ARM build, or manually from the repository root:

    uv run pytest tests/integration \
        --bootloader-bin build/bootloader/bootloader.bin \
        --bootloader-hex build/bootloader/bootloader.hex \
        --fw-bin build/tests/stub_fw/stub_fw_packaged.bin \
        --fw-hex build/tests/stub_fw/stub_fw.hex \
        --bootloader-map build/bootloader.map \
        --fw-map build/stub_fw.map
"""

from pathlib import Path
import pytest
from intelhex import IntelHex


def pytest_addoption(parser: pytest.Parser) -> None:
    parser.addoption(
        "--bootloader-bin",
        required=True,
        help="Path to the bootloader raw binary (bootloader.bin)",
    )
    parser.addoption(
        "--bootloader-hex",
        required=True,
        help="Path to the bootloader Intel HEX (bootloader.hex)",
    )
    parser.addoption(
        "--bootloader-packaged",
        required=False,
        default=None,
        help="Path to the padded bootloader binary (bootloader_packaged.bin)",
    )
    parser.addoption(
        "--fw-bin",
        required=True,
        help="Path to the packaged firmware binary (stub_fw_packaged.bin)",
    )
    parser.addoption(
        "--fw-hex",
        required=True,
        help="Path to the firmware Intel HEX (stub_fw.hex)",
    )
    parser.addoption(
        "--bootloader-map",
        required=True,
        help="Path to the bootloader link map (bootloader.map)",
    )
    parser.addoption(
        "--fw-map",
        required=True,
        help="Path to the firmware link map (stub_fw.map)",
    )


def _option_path(request: pytest.FixtureRequest, name: str) -> Path:
    val = request.config.getoption(name)
    assert isinstance(val, str)
    return Path(val)


def _load_hex(request: pytest.FixtureRequest, name: str) -> IntelHex:
    val = request.config.getoption(name)
    assert isinstance(val, str)
    return IntelHex(val)


@pytest.fixture(scope="session")
def bootloader_bin(request: pytest.FixtureRequest) -> bytes:
    return _option_path(request, "--bootloader-bin").read_bytes()


@pytest.fixture(scope="session")
def fw_bin(request: pytest.FixtureRequest) -> bytes:
    return _option_path(request, "--fw-bin").read_bytes()


@pytest.fixture(scope="session")
def bootloader_packaged(request: pytest.FixtureRequest) -> bytes | None:
    val = request.config.getoption("--bootloader-packaged")
    if val is None:
        return None
    return Path(val).read_bytes()


@pytest.fixture(scope="session")
def bl_hex(request: pytest.FixtureRequest) -> IntelHex:
    return _load_hex(request, "--bootloader-hex")


@pytest.fixture(scope="session")
def fw_hex(request: pytest.FixtureRequest) -> IntelHex:
    return _load_hex(request, "--fw-hex")


@pytest.fixture(scope="session")
def bootloader_map(request: pytest.FixtureRequest) -> str:
    return _option_path(request, "--bootloader-map").read_text()


@pytest.fixture(scope="session")
def fw_map(request: pytest.FixtureRequest) -> str:
    return _option_path(request, "--fw-map").read_text()
