"""tools/crc.py must match the STM32 CRC known answers."""

import pytest

from tools import crc as py_crc

# Same pairs as tests/unit/helpers/crc_known_answers.h (host Unity test).
CRC_KNOWN_ANSWERS = [
    (b"", 0xFFFFFFFF),
    (b"\x00", 0xC704DD7B),
    (b"\x01\x02\x03\x04", 0x1DABE74F),
    (b"123456789", 0xAFF19057),
]


@pytest.mark.parametrize("payload,expected", CRC_KNOWN_ANSWERS)
def test_crc_python_known_answers(payload: bytes, expected: int) -> None:
    assert py_crc.crc32_stm32(payload) == expected
