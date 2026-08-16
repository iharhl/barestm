"""
Firmware metadata footer - mirrors bootloader/fw_footer.h.
"""

import struct
from tools.layout import FW_FOOTER_SIZE


MAGIC = 0x31313043  # "C011" in LE order

FW_VERSION_DEFAULT = "1.0.0"
FW_VERSION_LEN = 8

# magic (4) + image_size (4) + image_crc (4) + version[8] (8) +
# reserved[11] (44) = 64 bytes total
_FOOTER_FMT = '<III8s11I'
_FOOTER_RESERVED = 11


def encode_version(version: str) -> bytes:
    """
    Encode a SemVer string into the footer's 8-byte field.
    """
    return version.encode("ascii")[:FW_VERSION_LEN].ljust(FW_VERSION_LEN, b'\x00')


def _decode_version(data: bytes) -> str:
    """
    Decode the footer's 8-byte version field back into a SemVer string.
    """
    return data.split(b'\x00', 1)[0].decode("ascii")


def get_version_major(version: str) -> int | None:
    """
    Get version major from a footer version string.
    """
    n = 0
    digits = 0
    for ch in version[:FW_VERSION_LEN]:
        if ch < "0" or ch > "9":
            break
        n = n * 10 + (ord(ch) - ord("0"))
        digits += 1
    return n if digits else None


def pack_footer(image_size: int, image_crc: int, version: str = FW_VERSION_DEFAULT) -> bytes:
    """
    Pack a 64-byte fw_footer_t (magic, size, crc, version, reserved).
    """
    footer = struct.pack(
        _FOOTER_FMT,
        MAGIC,
        image_size,
        image_crc,
        encode_version(version),
        *([0] * _FOOTER_RESERVED),
    )
    assert len(footer) == FW_FOOTER_SIZE, "Footer must be exactly 64 bytes"
    return footer


def unpack_footer(data: bytes) -> dict[str, object]:
    """
    Unpack a 64-byte fw_footer_t into a dict of its fields.
    """
    fields = struct.unpack(_FOOTER_FMT, data)
    return {
        "magic": fields[0],
        "image_size": fields[1],
        "image_crc": fields[2],
        "version": _decode_version(fields[3]),
    }