"""
Append a firmware metadata footer to a raw binary image.

Usage:
    append-footer <input.bin> <output.bin> [--version MAJOR.MINOR.PATCH]

Reads the binary, computes CRC-32, pads the image with 0xFF up to the
footer offset, and appends a fw_footer_t.

Layout sizes and addresses come from tools.layout (must match
bootloader/fw_footer.h - see tools/README.md). The output is exactly
FW_SIZE bytes and is flashed starting at FW_BASE.
"""

import pathlib
import re
import click
from tools import crc, footer
from tools.layout import FW_IMAGE_MAX, FW_SIZE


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
    help="Firmware SemVer MAJOR.MINOR.PATCH (default: footer.FW_VERSION_DEFAULT).",
)
def main(input_path: pathlib.Path, output_path: pathlib.Path, version: str | None) -> None:
    fw_data = input_path.read_bytes()

    if version is None:
        version = footer.FW_VERSION_DEFAULT
    elif (
        _VERSION_RE.match(version) is None or
        len(version) > footer.FW_VERSION_LEN - 1
    ):
        raise click.ClickException(
            f"invalid --version {version!r}; expected MAJOR.MINOR.PATCH "
            f"(components 1-2 digits, e.g. 1.0.0)"
        )

    image_size = len(fw_data)
    image_crc = crc.crc32_stm32(fw_data)

    if image_size > FW_IMAGE_MAX:
        raise click.ClickException(
            f"image too large ({image_size} B > {FW_IMAGE_MAX} B)")

    # Pad with 0xFF up to the footer address, then append the footer.
    # Total output of exactly FW_SIZE bytes.
    image = bytearray(b'\xFF' * FW_IMAGE_MAX)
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
