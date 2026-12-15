"""Build C152 images and checksums. Never opens a serial port."""
from __future__ import annotations

import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import sys

from platformio.project.config import ProjectConfig

ROOT = Path(__file__).resolve().parent
OUT = ROOT / "dist"


def run(*args):
    subprocess.run([sys.executable, "-m", *map(str, args)], cwd=ROOT, check=True)


def check_table(table):
    rows = []
    for offset in range(0, len(table) - 31, 32):
        magic, kind, subtype, address, size, label, flags = struct.unpack_from("<HBBII16sI", table, offset)
        if magic != 0x50AA:
            break
        rows.append((label.rstrip(b"\0"), kind, subtype, address, size))
    expected = [(b"nvs", 1, 2, 0x9000, 0x5000), (b"otadata", 1, 0, 0xe000, 0x2000),
                (b"app0", 0, 16, 0x10000, 0x640000)]
    if rows[:3] != expected:
        raise ValueError("Expected the Codex Watch 16 MB partition layout.")


def check_image(data):
    if (len(data) < 56 or data[0] != 0xe9 or data[12:14] != b"\x09\x00" or data[23] != 1
            or hashlib.sha256(data[:-32]).digest() != data[-32:]):
        raise ValueError("Invalid ESP32-S3 image header or checksum.")
    if re.search(rb"(?i)(?:[a-z]:[\\/]|/(?:home|users)/)[A-Za-z0-9_. -]+[\\/]", data):
        raise ValueError("Unexpected local path in image. Use default relative .pio directories.")


def checksum(path):
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    line = f"{digest}  {path.name}\n"
    path.with_suffix(".sha256").write_bytes(line.encode("ascii"))
    print(line, end="")


def main():
    os.chdir(ROOT)
    if (ROOT / "web/index.html").read_bytes().endswith(b"\0"):
        raise ValueError("Restore web/index.html from source after an interrupted build.")
    run("platformio", "run", "-e", "stopwatch", "-j", "6")
    config = ProjectConfig.get_instance()
    artifacts = Path(config.get("platformio", "build_dir")) / "stopwatch"
    packages = Path(config.get("platformio", "packages_dir"))
    ota = packages / "framework-arduinoespressif32/tools/partitions/boot_app0.bin"
    parts = [(0, artifacts / "bootloader.bin"), (0x8000, artifacts / "partitions.bin"),
             (0xe000, ota), (0x10000, artifacts / "firmware.bin")]
    boot, table, initial, app = [file.read_bytes() for _, file in parts]
    check_table(table)
    check_image(boot)
    check_image(app)
    if len(boot) > 0x8000 or len(table) > 0x1000 or len(initial) > 0x2000 or len(app) > 0x640000:
        raise ValueError("A segment exceeds its partition.")
    OUT.mkdir(exist_ok=True)
    full = OUT / "CodexWatch-C152.bin"
    update = OUT / "CodexWatch-C152-app.bin"
    args = [arg for offset, path in parts for arg in (hex(offset), path)]
    run("esptool", "--chip", "esp32s3", "merge_bin", "-o", full, *args)
    data = full.read_bytes()
    if len(data) != 0x10000 + len(app) or data[0x9000:0xe000] != b"\xff" * 0x5000:
        raise ValueError("Unexpected merged image or nonempty configuration partition.")
    for address, file in parts:
        expected = file.read_bytes()
        if data[address:address + len(expected)] != expected:
            raise ValueError(f"Wrong offset for {file.name}.")
    update.write_bytes(app)
    checksum(full)
    checksum(update)


if __name__ == "__main__":
    main()
