"""
Send a packaged firmware image to the bootloader over USART1.

Usage:
    fw-update --port /dev/cu.usbserial-XXXX <packaged.bin>

Reset the MCU while this is running (or shortly before). A valid image has a
200 ms listen window; an invalid image waits forever.
"""

import pathlib
import time

import click
import serial

from tools import iap


@click.command()
@click.argument(
    "image_path",
    type=click.Path(exists=True, dir_okay=False, path_type=pathlib.Path),
)
@click.option("--port", required=True, help="Serial device (USART1, 8N1).")
@click.option("--baud", default=115200, show_default=True)
@click.option(
    "--wait",
    default=15.0,
    show_default=True,
    help="Seconds to retry the enter magic while waiting for ACK.",
)
def main(image_path: pathlib.Path, port: str, baud: int, wait: float) -> None:
    image = image_path.read_bytes()
    try:
        version = iap.check_image(image)
    except ValueError as exc:
        raise click.ClickException(str(exc)) from exc

    ser = serial.Serial(port=port, baudrate=baud, timeout=0.05)
    deadline = time.monotonic() + wait
    click.echo(f"Waiting for bootloader on {port} (reset the MCU)...")

    try:
        # Flush leftover RX once
        ser.reset_input_buffer()
        ser.timeout = 2.0
        frame = iap.enter_frame(version)
        while time.monotonic() < deadline:
            ser.write(frame)
            got = ser.read(1)
            if got == iap.ACK:
                break
            if got == iap.NAK:
                status = ser.read(1)
                code = status[0] if status else -1
                raise click.ClickException(
                    f"bootloader rejected update, status={code}"
                )
        else:
            raise click.ClickException(
                "no ACK (K) from bootloader; reset during the listen window"
            )

        click.echo(f"Programming {len(image)} bytes...")
        ser.timeout = 5.0
        ser.write(image)
        result = ser.read(1)
        if result == iap.ACK:
            click.echo("Update OK")
            return
        if result == iap.NAK:
            status = ser.read(1)
            code = status[0] if status else -1
            raise click.ClickException(f"bootloader NAK, status={code}")
        raise click.ClickException(f"unexpected reply {result!r}")
    finally:
        ser.close()


if __name__ == "__main__":
    main()
