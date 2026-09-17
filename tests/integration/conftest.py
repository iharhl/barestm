"""
Shared fixtures for the build-artifact integration tests.
"""

from pathlib import Path

import pytest
from intelhex import IntelHex


def pytest_addoption(parser: pytest.Parser) -> None:
    parser.addoption(
        "--arm-build-dir",
        action="append",
        required=True,
        help="ARM CMake binary directory; repeat to check multiple configurations",
    )
    parser.addoption(
        "--consumer-build-dir",
        help="Optional consumer build directory (e.g. build/consume)",
    )


def pytest_generate_tests(metafunc: pytest.Metafunc) -> None:
    """
    Run tests using once per supplied `arm_build_dir` directory.
    Other tests run only once.
    """
    if "arm_build_dir" in metafunc.fixturenames:
        directories = metafunc.config.getoption("--arm-build-dir")
        assert isinstance(directories, list)
        metafunc.parametrize(
            "arm_build_dir", directories, indirect=True, scope="session", ids=directories
        )


@pytest.fixture(scope="session")
def arm_build_dir(request: pytest.FixtureRequest) -> Path:
    return Path(request.param)


@pytest.fixture(scope="session")
def consumer_map(request: pytest.FixtureRequest) -> str:
    directory = request.config.getoption("--consumer-build-dir")
    if directory is None:
        pytest.skip("Consumer checks require --consumer-build-dir")
    return (Path(directory) / "consume_fw.map").read_text()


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
