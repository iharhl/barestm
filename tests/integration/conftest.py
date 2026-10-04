"""
Shared fixtures for the build-artifact integration tests.
"""

from pathlib import Path

import pytest
from intelhex import IntelHex


EXAMPLE_TARGETS = {
    "direct_fw": ("direct_fw",),
    "malloc": ("malloc_fw",),
    "custom_fw": ("custom_fw",),
    "rtos_preempt": ("rtos_preempt_fw",),
    "watchdog": ("iwdg_fw", "wwdg_fw"),
    "log_rtt": ("log_rtt_fw",),
    "handoff": ("handoff_fw",),
    "crc": ("crc_fw",),
}


def pytest_addoption(parser: pytest.Parser) -> None:
    """Register build locations, optional example filters, and IAP expectations."""
    parser.addoption(
        "--arm-build-dir",
        action="append",
        help="ARM CMake binary directory; repeat for multiple configurations",
    )
    parser.addoption(
        "--example-build-root", action="append", default=[],
        help="Standalone example build root; repeat for multiple configurations",
    )
    parser.addoption(
        "--example-name", action="append", choices=list(EXAMPLE_TARGETS),
        help="Select examples to check; default: all",
    )
    parser.addoption(
        "--expect-iap", action="store_true",
        help="Require the handoff example to retain IAP application and bootloader code",
    )


def pytest_generate_tests(metafunc: pytest.Metafunc) -> None:
    """
    Artifact checks run per supplied build; constant contracts run once.
    """
    # Indirect parametrization lets all repository fixtures share each build path.
    if "arm_build_dir" in metafunc.fixturenames:
        directories = metafunc.config.getoption("--arm-build-dir") or []
        assert isinstance(directories, list)
        metafunc.parametrize(
            "arm_build_dir", directories, indirect=True, scope="session", ids=directories
        )

    if {"example_build_dir", "handoff_build_dir"}.intersection(metafunc.fixturenames):
        # Expand selected roots/projects into one case for each application target.
        roots = metafunc.config.getoption("--example-build-root")
        names = metafunc.config.getoption("--example-name") or list(EXAMPLE_TARGETS)
        cases = [
            (Path(root) / name, name, target)
            for root in roots for name in names for target in EXAMPLE_TARGETS[name]
        ]
        # Reject a filter that would silently omit the requested IAP coverage.
        if metafunc.config.getoption("--expect-iap") and not any(
            name == "handoff" for _, name, _ in cases
        ):
            raise pytest.UsageError("--expect-iap requires a handoff example build")
        if "handoff_build_dir" in metafunc.fixturenames:
            # Packaging is checked once per handoff build, rather than for every demo.
            directories = [
                directory for directory, name, _ in cases if name == "handoff"
            ]
            metafunc.parametrize(
                "handoff_build_dir", directories, ids=list(map(str, directories))
            )
            return
        # General image and feature checks run for every selected target.
        metafunc.parametrize(
            "example_build_dir,example_name,target_name", cases,
            ids=[f"{directory}/{target}" for directory, _, target in cases],
        )


@pytest.fixture(scope="session")
def arm_build_dir(request: pytest.FixtureRequest) -> Path:
    """Resolve one parametrized repository build directory for artifact fixtures."""
    return Path(request.param)


@pytest.fixture(scope="session")
def bootloader_bin(arm_build_dir: Path) -> bytes:
    return (arm_build_dir / "bootloader" / "bootloader.bin").read_bytes()


@pytest.fixture(scope="session")
def bootloader_packaged(arm_build_dir: Path) -> bytes:
    return (arm_build_dir / "bootloader" / "bootloader_packaged.bin").read_bytes()


@pytest.fixture(scope="session")
def fw_bin(arm_build_dir: Path) -> bytes:
    # Firmware footer tests need the complete slot, including padding and metadata.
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


# Linker maps reveal MEMORY regions and symbols that survived garbage collection.
@pytest.fixture(scope="session")
def bootloader_map(arm_build_dir: Path) -> str:
    return (arm_build_dir / "bootloader" / "bootloader.map").read_text()


@pytest.fixture(scope="session")
def fw_map(arm_build_dir: Path) -> str:
    return (arm_build_dir / "tests" / "stub_fw" / "stub_fw.map").read_text()
