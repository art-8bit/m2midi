#!/usr/bin/env python3
"""Build the M5Burner/GitHub release package for M2MIDI.

Requires a completed PlatformIO build:

    pio run -e esp32-s3-devkitc-1

Outputs (in release/):
  * m2midi-v<VERSION>-cardputer-adv.bin  — merged image, flash at 0x0
  * firmware/*_0xADDR.bin           — individual segments (M5Burner layout)
  * m5burner.json                   — catalog/local import metadata
  * SHA256SUMS                      — checksums for all binary files
"""

import hashlib
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / ".pio" / "build" / "esp32-s3-devkitc-1"
OUT = ROOT / "release"
FW_OUT = OUT / "firmware"

ESPTOOL = Path(
    os.environ.get(
        "ESPTOOL",
        str(Path.home() / ".platformio/packages/tool-esptool/esptool"),
    )
)
BOOT_APP0 = Path(
    os.environ.get(
        "BOOT_APP0",
        str(
            Path.home()
            / ".platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
        ),
    )
)

# Order matters: these are the exact offsets used by PlatformIO when uploading.
SEGMENTS = [
    (0x00000, BUILD / "bootloader.bin", "bootloader_0x0.bin"),
    (0x08000, BUILD / "partitions.bin", "partitions_0x8000.bin"),
    (0x0E000, BOOT_APP0, "boot_app0_0xe000.bin"),
    (0x10000, BUILD / "firmware.bin", "firmware_0x10000.bin"),
]


def fail(message: str) -> None:
    print(f"ERROR: {message}", file=sys.stderr)
    sys.exit(1)


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as file:
        for chunk in iter(lambda: file.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def main() -> None:
    version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    if not version:
        fail("VERSION is empty")

    for address, source, _ in SEGMENTS:
        if not source.is_file():
            fail(f"missing {source} — run `pio run -e esp32-s3-devkitc-1` first")
    if not ESPTOOL.is_file():
        fail(f"esptool not found: {ESPTOOL} (set ESPTOOL=...)")

    merged = OUT / f"m2midi-v{version}-cardputer-adv.bin"

    FW_OUT.mkdir(parents=True, exist_ok=True)
    command = [str(ESPTOOL), "--chip", "esp32s3", "merge-bin", "-o", str(merged)]
    for address, source, _ in SEGMENTS:
        command += [hex(address), str(source)]
    subprocess.run(command, check=True)

    # Verify that every segment landed at its expected offset.
    with merged.open("rb") as image:
        for address, source, _ in SEGMENTS:
            image.seek(address)
            actual = image.read(source.stat().st_size)
            if actual != source.read_bytes():
                fail(f"verification failed for {source.name} at {hex(address)}")

    # Individual files for the M5Burner firmware/ folder layout.
    for _, source, name in SEGMENTS:
        shutil.copyfile(source, FW_OUT / name)

    metadata = {
        "name": "M2MIDI",
        "description": "BLE MIDI keyboard firmware for M5Stack Cardputer ADV",
        "keywords": "Cardputer ADV, Cardputer-Adv, MIDI, BLE, keyboard, Arduino",
        "author": "art-8bit",
        "repository": "https://github.com/art-8bit/m2midi",
        "firmware_category": [
            {
                "Cardputer-Adv": {
                    "path": "firmware",
                    "device": ["Cardputer-Adv"],
                    "default_baud": 1500000,
                }
            }
        ],
        "version": version,
        "framework": "Arduino",
    }
    (OUT / "m5burner.json").write_text(
        json.dumps(metadata, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )

    binaries = [merged] + [FW_OUT / name for _, _, name in SEGMENTS]
    checksums = "\n".join(
        f"{sha256(path)}  {path.relative_to(ROOT).as_posix()}" for path in binaries
    )
    (OUT / "SHA256SUMS").write_text(checksums + "\n", encoding="utf-8")

    print(f"Version: {version}")
    print(f"Merged image: {merged.relative_to(ROOT)} ({merged.stat().st_size} bytes)")
    print("Flash the merged image at 0x0:")
    print(f"  esptool --chip esp32s3 write-flash 0x0 {merged.name}")
    print(f"Package: {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
