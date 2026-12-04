#!/usr/bin/env python3
"""Real guest smoke test; absence of QEMU is NOT a successful result."""
from pathlib import Path
import argparse
import os
import re
import select
import shutil
import subprocess
import sys
import time

CPU_PROFILES = {"qemu64": "AuthenticAMD", "core2duo": "GenuineIntel"}

MARKERS = (
    "GENESIS_BOOT_STAGE0: x86_64 long mode",
    "GENESIS_IDT_CHECK: OK",
    "GENESIS_MEMORY_MAP_CHECK: OK",
    "GENESIS_FRAME_POOL_CHECK: OK",
    "GENESIS_SCHEDULER_CHECK: OK",
    "GENESIS_KERNEL_READY: stage0 exception bootstrap",
)

def verify_markers(output: str) -> None:
    cursor = 0
    for marker in MARKERS:
        position = output.find(marker, cursor)
        if position < 0:
            raise ValueError(f"Missing or out-of-order marker: {marker}")
        cursor = position + len(marker)
    if "GENESIS_PANIC" in output or "CHECK: FAIL" in output:
        raise ValueError("Guest signaled panic or failed check")

def verify_memory_report(output: str, memory_mib: int) -> None:
    entries = re.findall(r"^GENESIS_MEMORY_MAP_ENTRIES: ([0-9]{1,8})\r?$", output, re.MULTILINE)
    usable = re.findall(r"^GENESIS_MEMORY_MAP_USABLE_BYTES: ([0-9]{1,20})\r?$", output, re.MULTILINE)
    if len(entries) != 1 or len(usable) != 1 or int(entries[0]) == 0:
        raise ValueError("Missing or invalid memory-map summary")
    # BIOS and devices reserve some guest RAM. This is a check for the
    # isolated PC emulator, not a limit assumed by the kernel.
    if not (memory_mib - 16) * (1 << 20) <= int(usable[0]) <= memory_mib * (1 << 20):
        raise ValueError("Usable-memory total does not match the configured guest")

def verify_cpu_report(output: str, expected_vendor: str) -> None:
    vendors = re.findall(r"^GENESIS_CPU_VENDOR: ([A-Za-z0-9]{12})\r?$", output, re.MULTILINE)
    signatures = re.findall(r"^GENESIS_CPU_SIGNATURE: [0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,2}\r?$",
                            output, re.MULTILINE)
    if vendors != [expected_vendor] or len(signatures) != 1:
        raise ValueError("Missing CPU signature or unexpected emulated CPU vendor")

def verify_rust_report(output: str, expected: bool) -> None:
    marker = "GENESIS_RUST_ABI_CHECK: OK"
    if expected:
        if output.splitlines().count(marker) != 1 or output.index(marker) >= output.index(MARKERS[-1]):
            raise ValueError("Rust ABI was not confirmed before kernel ready")
    elif marker in output:
        raise ValueError("Unexpected Rust ABI marker in the default kernel")

def verify_timer_report(output: str, expected: bool) -> None:
    samples = re.findall(r"^GENESIS_PIT_TICKS: ([0-9]{1,3})\r?$", output, re.MULTILINE)
    marker = "GENESIS_PIT_CHECK: OK"
    if not expected:
        if "GENESIS_PIT_" in output:
            raise ValueError("Unexpected PIT output in default kernel")
        return
    if samples != ["5"] or output.splitlines().count(marker) != 1:
        raise ValueError("Five PIT IRQs were not confirmed")
    if not output.index("GENESIS_PIT_TICKS:") < output.index(marker) < output.index(MARKERS[-1]):
        raise ValueError("PIT report outside expected boot order")

def smoke(iso: Path, seconds: float = 15, memory_mib: int = 256, cpu: str = "qemu64",
          expect_rust: bool = False, expect_timer: bool = False) -> str:
    binary = shutil.which("qemu-system-x86_64")
    if binary is None:
        raise RuntimeError("QEMU is not installed: no real boot verification")
    expected_vendor = CPU_PROFILES[cpu]
    command = [binary, "-machine", "accel=tcg", "-cpu", cpu, "-m", f"{memory_mib}M", "-smp", "1", "-nic", "none",
               "-boot", "d", "-cdrom", str(iso), "-display", "none",
               "-serial", "stdio", "-monitor", "none", "-no-reboot"]
    proc = subprocess.Popen(command, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, bufsize=0)
    assert proc.stdout is not None
    result = bytearray()
    deadline = time.monotonic() + seconds
    try:
        while time.monotonic() < deadline:
            ready, _, _ = select.select([proc.stdout], [], [], 0.2)
            if ready:
                data = os.read(proc.stdout.fileno(), 65536)
                if not data:
                    break
                result.extend(data)
                if len(result) > 1024 * 1024:
                    raise RuntimeError("Excessive guest output")
                decoded = result.decode("utf-8", errors="replace")
                if MARKERS[-1] in decoded:
                    verify_markers(decoded)
                    verify_memory_report(decoded, memory_mib)
                    verify_cpu_report(decoded, expected_vendor)
                    verify_rust_report(decoded, expect_rust)
                    verify_timer_report(decoded, expect_timer)
                    return decoded
        decoded = result.decode("utf-8", errors="replace")
        try:
            verify_markers(decoded)
            verify_memory_report(decoded, memory_mib)
            verify_cpu_report(decoded, expected_vendor)
            verify_rust_report(decoded, expect_rust)
            verify_timer_report(decoded, expect_timer)
        except ValueError as exc:
            code = proc.poll()
            if code is None and time.monotonic() < deadline:
                try:
                    code = proc.wait(timeout=max(0.001, min(0.2, deadline - time.monotonic())))
                except subprocess.TimeoutExpired:
                    pass
            reason = f"QEMU exit {code}" if code is not None else "No verified boot before timeout"
            tail = decoded[-4096:].strip() or "(no emulator output)"
            raise RuntimeError(f"{reason}: {exc}\n{tail}") from exc
        return decoded
    finally:
        if proc.poll() is None:
            proc.terminate()
        try:
            proc.wait(timeout=2)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=2)
        finally:
            proc.stdout.close()

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path)
    parser.add_argument("--timeout", type=float, default=15)
    parser.add_argument("--memory-mib", type=int, choices=(128, 256, 512), default=256)
    parser.add_argument("--cpu", choices=CPU_PROFILES, default="qemu64")
    parser.add_argument("--expect-rust-abi", action="store_true")
    parser.add_argument("--expect-timer", action="store_true")
    args = parser.parse_args()
    try:
        out = smoke(args.iso, args.timeout, args.memory_mib, args.cpu, args.expect_rust_abi, args.expect_timer)
    except (ValueError, RuntimeError, OSError) as exc:
        print(f"QEMU SMOKE FAILED: {exc}", file=sys.stderr)
        raise SystemExit(1) from exc
    print(out)
    print("QEMU SMOKE PASSED")
