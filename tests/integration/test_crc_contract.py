"""tools/crc.py must match the shared STM32 CRC known-answer set."""

import pytest

from tools import crc as py_crc
from tests.helpers.crc_known_answers import CRC_KNOWN_ANSWERS


@pytest.mark.parametrize("payload,expected", CRC_KNOWN_ANSWERS)
def test_crc_python_known_answers(payload: bytes, expected: int) -> None:
    assert py_crc.crc32_stm32(payload) == expected
