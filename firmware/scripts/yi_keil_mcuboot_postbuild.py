#!/usr/bin/env python3
"""
File: yi_keil_mcuboot_postbuild.py
Function: Package a Keil AXF as MCUboot upgrade and factory-flash images.
Author: Don
Date: 2026-07-28
Version: 1.0.0
"""

import argparse
import shutil
import subprocess
import sys
from pathlib import Path


FLASH_BASE = 0x0800C000
HEADER_SIZE = "0x200"
SLOT_SIZE = "0x18000"
ALIGNMENT = "2"


def run(command: list[str]) -> None:
    """Run one packaging tool and stop immediately if it fails."""
    subprocess.run(command, check=True)


def hex_record(address: int, record_type: int, payload: bytes) -> str:
    """Encode one Intel HEX record with its two's-complement checksum."""
    body = bytes((len(payload), (address >> 8) & 0xFF, address & 0xFF,
                  record_type)) + payload
    checksum = (-sum(body)) & 0xFF
    return ":" + (body + bytes((checksum,))).hex().upper()


def binary_to_hex(binary: Path, output: Path, base_address: int) -> None:
    """Write a binary image as addressed Intel HEX records."""
    data = binary.read_bytes()
    records: list[str] = []
    upper_address = -1

    for offset in range(0, len(data), 16):
        absolute = base_address + offset
        current_upper = absolute >> 16
        if current_upper != upper_address:
            upper_address = current_upper
            records.append(hex_record(
                0, 4, upper_address.to_bytes(2, byteorder="big")))
        records.append(hex_record(
            absolute & 0xFFFF, 0, data[offset:offset + 16]))
    records.append(hex_record(0, 1, b""))
    output.write_text("\n".join(records) + "\n", encoding="ascii")


def main() -> None:
    """Parse Keil build paths and generate all application artifacts."""
    parser = argparse.ArgumentParser()
    parser.add_argument("--axf", required=True, type=Path)
    parser.add_argument("--output-dir", required=True, type=Path)
    parser.add_argument("--version-file", required=True, type=Path)
    arguments = parser.parse_args()

    repository = Path(__file__).resolve().parents[2]
    yi_core = repository / "YiCore"
    imgtool = yi_core / "third_party" / "mcuboot" / "scripts" / "imgtool.py"
    package_tool = yi_core / "scripts" / "yi_mcuboot_package.py"
    fromelf = shutil.which("fromelf")
    fallback_fromelf = Path(
        "C:/Keil_v5/ARM/ARMCLANG/Bin/fromelf.exe")
    version = arguments.version_file.read_text(encoding="ascii").strip()
    output_dir = arguments.output_dir.resolve()
    raw_binary = output_dir / "ECG.raw.bin"
    mcuboot_binary = output_dir / "ECG.mcuboot.bin"
    factory_binary = output_dir / "ECG.factory.bin"
    factory_hex = output_dir / "ECG.factory.hex"
    upgrade_package = output_dir / "ECG.upgrade.bin"

    if (fromelf is None) and fallback_fromelf.is_file():
        fromelf = str(fallback_fromelf)
    if fromelf is None:
        raise RuntimeError("fromelf was not found in the Keil build PATH")
    output_dir.mkdir(parents=True, exist_ok=True)
    run([fromelf, "--bin", "--output", str(raw_binary),
         str(arguments.axf.resolve())])

    common_arguments = [
        sys.executable, str(imgtool), "sign",
        "--header-size", HEADER_SIZE,
        "--align", ALIGNMENT,
        "--slot-size", SLOT_SIZE,
        "--version", version,
        "--pad-header",
    ]
    run(common_arguments + [str(raw_binary), str(mcuboot_binary)])
    run(common_arguments + ["--confirm", str(raw_binary),
                             str(factory_binary)])
    binary_to_hex(factory_binary, factory_hex, FLASH_BASE)
    run([
        sys.executable, str(package_tool),
        "--input", str(mcuboot_binary),
        "--output", str(upgrade_package),
        "--hardware-id", "1",
        "--version", version,
    ])
    print(f"MCUboot factory image: {factory_hex}")
    print(f"UART upgrade package: {upgrade_package}")


if __name__ == "__main__":
    main()
