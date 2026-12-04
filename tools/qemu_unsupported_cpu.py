#!/usr/bin/env python3
"""Confirm that a known 32-bit virtual CPU is rejected before long mode."""
import argparse
from pathlib import Path
import shutil
import subprocess

MARKER = "GENESIS_CPU_UNSUPPORTED: x86-64, PAE and MSR required"

def verify_rejection(output: str) -> None:
    lines = output.splitlines()
    if lines.count(MARKER) != 1:
        raise ValueError("Missing or repeated unsupported-CPU diagnostic")
    if "GENESIS_BOOT_STAGE0:" in output or "GENESIS_KERNEL_READY:" in output:
        raise ValueError("Guest entered the 64-bit kernel on the unsupported CPU")

def check(iso: Path, seconds: float = 4) -> str:
    binary = shutil.which("qemu-system-x86_64")
    if binary is None:
        raise RuntimeError("QEMU is not installed: no real boot verification")
    try:
        r = subprocess.run(
            [binary, "-machine", "accel=tcg", "-cpu", "pentium3", "-m", "128M",
             "-boot", "d", "-cdrom", str(iso), "-display", "none", "-serial", "stdio",
             "-monitor", "none", "-no-reboot"],
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=seconds, check=False,
        )
    except subprocess.TimeoutExpired as exc:
        # A rejected guest stops in HLT with interrupts disabled; timeout is
        # expected only if the serial output proves where it stopped.
        output = (exc.stdout or b"").decode("utf-8", errors="replace")
        verify_rejection(output)
        return output
    raise RuntimeError(f"QEMU exited unexpectedly ({r.returncode}): "
                       + r.stdout.decode("utf-8", errors="replace")[-4096:])

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path)
    args = parser.parse_args()
    try:
        print(check(args.iso).strip())
    except (ValueError, RuntimeError, OSError) as exc:
        parser.exit(1, f"QEMU CPU REJECTION FAILED: {exc}\n")
    print("QEMU CPU REJECTION PASSED")
