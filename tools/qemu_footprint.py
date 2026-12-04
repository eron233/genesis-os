#!/usr/bin/env python3
"""Compare the guest's diagnostic image span with the ELF PT_LOAD envelope."""
import re
import struct
import sys
from pathlib import Path
from tools.qemu_smoke import smoke


def elf_load_span(blob: bytes) -> tuple[int, int]:
    if len(blob) < 64 or blob[:6] != b"\x7fELF\x02\x01":
        raise ValueError("Expected little-endian ELF64")
    offset = struct.unpack_from("<Q", blob, 32)[0]
    stride, count = struct.unpack_from("<HH", blob, 54)
    if stride < 56 or not count or offset + stride * count > len(blob):
        raise ValueError("Invalid program headers")
    spans = []
    for n in range(count):
        kind, _, _, _, start, _, memsz, _ = struct.unpack_from(
            "<IIQQQQQQ", blob, offset + n * stride)
        if kind == 1 and memsz:
            spans.append((start, start + memsz))
    if not spans or max(end for _, end in spans) > 1 << 30:
        raise ValueError("No bounded PT_LOAD envelope")
    return min(start for start, _ in spans) & ~4095, (max(end for _, end in spans) + 4095) & ~4095


def read_range(output: str, label: str) -> tuple[int, int]:
    matches = re.findall(rf"^{re.escape(label)}: (0x[0-9a-f]{{16}}) (0x[0-9a-f]{{16}})\r?$",
                         output, re.MULTILINE)
    if len(matches) != 1:
        raise ValueError(f"Expected one {label} range")
    start, end = (int(x, 16) for x in matches[0])
    return start, end


def verify_footprint(output: str, expected: tuple[int, int]) -> None:
    if read_range(output, "GENESIS_IMAGE_RANGE") != expected:
        raise ValueError("Guest image range does not match ELF load pages")


def verify_boot_metadata(output: str, image: tuple[int, int]) -> None:
    prefix = read_range(output, "GENESIS_MB_PREFIX")
    mmap = read_range(output, "GENESIS_MB_MAP")
    if not 0 < prefix[0] < prefix[1] <= 1 << 30 or prefix[1] - prefix[0] != 52:
        raise ValueError("Invalid Multiboot information prefix")
    if not 0 < mmap[0] < mmap[1] <= 1 << 30 or not 24 <= mmap[1] - mmap[0] <= 1 << 20:
        raise ValueError("Invalid Multiboot memory map bounds")
    ranges = sorted((prefix, mmap, image))
    if any(left[1] > right[0] for left, right in zip(ranges, ranges[1:])):
        raise ValueError("Multiboot metadata overlaps the image or another range")


if __name__ == "__main__":
    try:
        elf, iso = map(Path, sys.argv[1:])
        start, end = elf_load_span(elf.read_bytes())
        output = smoke(iso)
        verify_footprint(output, (start, end))
        verify_boot_metadata(output, (start, end))
        print("QEMU Multiboot prefix and memory map ranges verified")
        print(f"QEMU image pages match ELF: [0x{start:x}, 0x{end:x})")
    except (ValueError, RuntimeError, OSError) as exc:
        raise SystemExit(f"FOOTPRINT FAILED: {exc}") from exc
