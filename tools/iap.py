"""
UART IAP protocol helpers. Mirrors bootloader/fw_iap.h.

Enter: little-endian FW_MAGIC (pack identity) then 8 version bytes (NUL-padded).
Bootloader ACKs with 'K' after erasing the firmware slot, or NAKs if the
incoming major is lower than a still-valid installed image (or unparsable).
Host then sends exactly FW_SIZE bytes (a packaged image).
Success is a second 'K'; failure is 'N' plus a one-byte fw_status_t.
"""

from tools.footer import (
    FW_MAGIC,
    encode_version,
    get_version_major,
    unpack_footer,
)
from tools.layout import FW_FOOTER_SIZE, FW_MAGIC_SIZE, FW_SIZE

ACK = b"K"
NAK = b"N"
ENTER = FW_MAGIC.to_bytes(FW_MAGIC_SIZE, "little")
IAP_LISTEN_MS = 200


def enter_frame(version: str) -> bytes:
    return ENTER + encode_version(version)


def image_version(image: bytes) -> str:
    meta = unpack_footer(image[-FW_FOOTER_SIZE:])
    return str(meta["version"])


def check_image(image: bytes) -> str:
    """
    Validate a packaged image and return its footer version.
    """
    if len(image) != FW_SIZE:
        raise ValueError(
            f"IAP image must be {FW_SIZE} bytes (packaged.bin), got {len(image)}"
        )
    version = image_version(image)
    if get_version_major(version) is None:
        raise ValueError(
            f"IAP image footer version {version!r} has no parseable major"
        )
    return version
