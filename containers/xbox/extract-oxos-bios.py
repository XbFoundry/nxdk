"""Extract the full-size serial-debug BIOS from an OXOS release archive."""

import re
import sys
from pathlib import Path
from zipfile import ZipFile


SERIAL_BIOS = re.compile(
    r"OXOS/bios/serial_debug_bios/bios_v[0-9][A-Za-z0-9._-]*_serial\.bin"
)


def extract_serial_bios(archive_path, destination):
    """Copy the sole full-size serial-debug image to the given file."""
    with ZipFile(archive_path) as archive:
        images = [
            entry for entry in archive.infolist()
            if SERIAL_BIOS.fullmatch(entry.filename)
        ]
        if len(images) != 1:
            raise ValueError(
                f"Expected one full-size serial BIOS in {archive_path}, "
                f"found {len(images)}."
            )
        destination.write_bytes(archive.read(images[0]))


if __name__ == "__main__":
    try:
        extract_serial_bios(Path(sys.argv[1]), Path(sys.argv[2]))
    except ValueError as error:
        sys.exit(str(error))
