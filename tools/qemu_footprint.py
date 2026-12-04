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


def verify_footprint(output: str, expected: tuple[int, int]) -> None:
    matches = re.findall(r"^GENESIS_IMAGE_RANGE: (0x[0-9a-f]{16}) (0x[0-9a-f]{16})\r?$",
                         output, re.MULTILINE)
    if len(matches) != 1 or tuple(int(x, 16) for x in matches[0]) != expected:
        raise ValueError("Guest image range does not match ELF load pages")


if __name__ == "__main__":
    try:
        elf, iso = map(Path, sys.argv[1:])
        start, end = elf_load_span(elf.read_bytes())
        output = smoke(iso)
        verify_footprint(output, (start, end))
        print(f"QEMU image pages match ELF: [0x{start:x}, 0x{end:x})")
    except (ValueError, RuntimeError, OSError) as exc:
        raise SystemExit(f"FOOTPRINT FAILED: {exc}") from exc
