"""
Append a firmware metadata footer to a raw binary image.

Usage:
    append-footer <input.bin> <output.bin> [--version MAJOR.MINOR.PATCH]

Reads the binary, computes CRC-32, pads the image with 0xFF up to the
footer address, and appends a 64-byte fw_footer_t.

The output is exactly FW_SIZE (28 KB) bytes and is flashed starting at
FW_BASE = 0x08001000:

    Offset 0x0000-0x6FBF:  firmware image (input.bin + 0xFF padding)
    Offset 0x6FC0-0x6FFF:  fw_footer_t (64 bytes, at FW_FOOTER)
"""

import pathlib
import re
import click
from tools import crc, footer
from tools.layout import FOOTER_OFFSET, FW_SIZE


_VERSION_RE = re.compile(r"^\d{1,2}\.\d{1,2}\.\d{1,2}$")


@click.command()
@click.argument(
    "input_path",
    required=True,
    type=click.Path(exists=True, dir_okay=False, path_type=pathlib.Path),
)
@click.argument(
    "output_path",
    required=True,
    type=click.Path(dir_okay=False, path_type=pathlib.Path),
)
@click.option(
    "--version",
    default=None,
    help="Firmware SemVer MAJOR.MINOR.PATCH (default: footer.VERSION).",
)
def main(input_path: pathlib.Path, output_path: pathlib.Path, version: str | None) -> None:
    fw_data = input_path.read_bytes()

    if version is None:
        version = footer.VERSION
    elif (
        _VERSION_RE.match(version) is None or
        len(version) > footer._VERSION_LEN - 1
    ):
        raise click.ClickException(
            f"invalid --version {version!r}; expected MAJOR.MINOR.PATCH "
            f"(components 1-2 digits, e.g. 1.0.0)"
        )

    image_size = len(fw_data)
    image_crc = crc.crc32_stm32(fw_data)

    if image_size > FOOTER_OFFSET:
        raise click.ClickException(
            f"image too large ({image_size} B > {FOOTER_OFFSET} B)")

    # Pad with 0xFF up to the footer address, then append the footer.
    # Total output of exactly FW_SIZE bytes.
    image = bytearray(b'\xFF' * FOOTER_OFFSET)
    image[:image_size] = fw_data
    image += footer.pack_footer(image_size, image_crc, version)

    output_path.write_bytes(image)
    click.echo(
        f"Packaged {image_size} bytes, CRC=0x{image_crc:08X}, "
        f"version v{version}, "
        f"padded to {FW_SIZE} bytes"
    )


if __name__ == '__main__':
    main()
