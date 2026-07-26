"""
CRC-32 as computed by the STM32 hardware CRC peripheral.

Default parameters: polynomial 0x04C11DB7, no bit reflection,
no final XOR, initial value 0xFFFFFFFF.
"""

import struct


def crc32_stm32(data: bytes, init: int = 0xFFFFFFFF) -> int:
    """
    Args:
        data: bytes-like object to CRC.
        init: initial CRC value (default=0xFFFFFFFF).

    Returns:
        32-bit CRC value.
    """
    crc = init
    poly = 0x04C11DB7

    # Pad to a 4-byte boundary with zeros so every group of 4 bytes
    # forms a complete little-endian word.
    pad_len = (4 - len(data) % 4) % 4
    if pad_len:
        data = data + b'\x00' * pad_len

    for i in range(0, len(data), 4):
        # Unpack 4 bytes as a little-endian 32-bit unsigned integer.
        word = struct.unpack('<I', data[i:i + 4])[0]
        crc ^= word
        # 32 iterations of the polynomial division step.
        for _ in range(32):
            if crc & 0x80000000:
                crc = (crc << 1) ^ poly
            else:
                crc <<= 1
        crc &= 0xFFFFFFFF

    return crc
