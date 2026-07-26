"""
Pad a raw binary image to a fixed partition size with 0xFF.

Usage:
    pad-bin <input.bin> <output.bin> [--size BYTES]
"""

import pathlib
import click
from tools.layout import BL_SIZE


@click.command()
@click.argument(
    "input_path",
    type=click.Path(exists=True, dir_okay=False, path_type=pathlib.Path),
)
@click.argument(
    "output_path",
    type=click.Path(dir_okay=False, path_type=pathlib.Path),
)
@click.option(
    "-s", "--size",
    default=BL_SIZE,
    type=int,
    show_default=True,
    help="Total output size in bytes (default: bootloader partition size).",
)
def main(input_path: pathlib.Path, output_path: pathlib.Path, size: int) -> None:
    data = input_path.read_bytes()

    if len(data) > size:
        raise click.ClickException(
            f"input too large ({len(data)} B > {size} B)"
        )

    output = bytearray(b'\xFF' * size)
    output[:len(data)] = data

    output_path.write_bytes(output)
    click.echo(
        f"Padded {len(data)} bytes to {size} bytes "
        f"({size - len(data)} B of 0xFF tail)"
    )


if __name__ == '__main__':
    main()