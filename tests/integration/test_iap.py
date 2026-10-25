"""IAP image checks, version parse, and C/Python constant contract."""

from pathlib import Path

import pytest

from tests.integration.helpers.c_constants import print_constants
from tools import footer, iap
from tools.layout import FW_FOOTER_SIZE, FW_MAGIC, FW_SIZE

REPO_ROOT = Path(__file__).resolve().parents[2]
HELPER_SRC = Path(__file__).resolve().parent / "helpers" / "print_iap_constants.c"


def _packaged(version: str) -> bytes:
    """Construct a full-slot fixture with versioned footer metadata."""
    image = bytearray(FW_SIZE)
    image[-FW_FOOTER_SIZE:] = footer.pack_footer(256, 0, version)
    return bytes(image)


def test_check_image_accepts_fw_size() -> None:
    assert iap.check_image(_packaged("1.0.0")) == "1.0.0"


def test_check_image_rejects_wrong_size() -> None:
    with pytest.raises(ValueError):
        iap.check_image(b"")


def test_check_image_rejects_unparsable_version() -> None:
    with pytest.raises(ValueError):
        iap.check_image(_packaged("x.0.0"))


@pytest.mark.parametrize(
    "version,expected",
    [
        ("1.4.2", 1),
        ("1x", 1),
        ("2.0.0", 2),
        ("", None),
        ("x.0.0", None),
    ],
)
def test_get_version_major(version: str, expected: int | None) -> None:
    assert footer.get_version_major(version) == expected


def test_iap_constants_match_c() -> None:
    """
    Compile a host helper against the firmware headers, then compare its output
    with the Python values used to send updates and construct footer metadata.
    """
    c_values = print_constants(
        HELPER_SRC,
        [
            REPO_ROOT / "bootloader",
            REPO_ROOT / "core",
            REPO_ROOT / "device" / "stm32c011xx",
            # Host stand-ins for the arch headers (cpu.h); must precede
            # the arch dir, which supplies scs.h.
            REPO_ROOT / "tests" / "unit" / "stubs",
            REPO_ROOT / "device" / "arch" / "armv6m",
        ],
    )
    assert c_values["IAP_ACK"] == iap.ACK[0]
    assert c_values["IAP_NAK"] == iap.NAK[0]
    assert c_values["FW_VERSION_SIZE"] == footer.FW_VERSION_SIZE
    assert c_values["FW_MAGIC"] == FW_MAGIC
