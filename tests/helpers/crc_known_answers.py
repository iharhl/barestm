"""
Known-answer inputs for the STM32 CRC-32/MPEG2 algorithm.

Used by tests/integration/test_crc_contract.py against tools/crc.py.
Must stay in sync with tests/helpers/crc_known_answers.h (host Unity test).
Not packaging/runtime tooling - test data only.
"""

CRC_KNOWN_ANSWERS = [
    (b"", 0xFFFFFFFF),
    (b"\x00", 0xC704DD7B),
    (b"\x01\x02\x03\x04", 0x1DABE74F),
    (b"123456789", 0xAFF19057),
]
