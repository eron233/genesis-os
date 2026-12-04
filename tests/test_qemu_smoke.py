import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch
from tools.qemu_smoke import MARKERS, smoke, verify_markers, verify_memory_report, verify_cpu_report, verify_rust_report

class MarkerTest(unittest.TestCase):
    def test_all_markers(self):
        verify_markers("\r\n".join(MARKERS) + "\r\n")
    def test_missing_idt(self):
        with self.assertRaises(ValueError):
            verify_markers("\n".join(m for m in MARKERS if "IDT" not in m))
    def test_wrong_order(self):
        with self.assertRaises(ValueError):
            verify_markers("\n".join(reversed(MARKERS)))
    def test_guest_panic(self):
        with self.assertRaises(ValueError):
            verify_markers("\n".join(MARKERS) + "\nGENESIS_PANIC")

    def test_memory_report_must_track_the_configured_guest(self):
        good = "GENESIS_MEMORY_MAP_ENTRIES: 7\nGENESIS_MEMORY_MAP_USABLE_BYTES: 133824512\n"
        verify_memory_report(good, 128)
        for invalid in ("", good + good, good.replace(": 7", ": 0")):
            with self.assertRaises(ValueError):
                verify_memory_report(invalid, 128)
        with self.assertRaises(ValueError):
            verify_memory_report(good, 512)

    def test_cpu_report_rejects_a_different_profile(self):
        good = "GENESIS_CPU_VENDOR: GenuineIntel\nGENESIS_CPU_SIGNATURE: 6.15.11\n"
        verify_cpu_report(good, "GenuineIntel")
        for bad in ("", good + good, good.replace("GenuineIntel", "AuthenticAMD")):
            with self.assertRaises(ValueError):
                verify_cpu_report(bad, "GenuineIntel")

    def test_rust_marker_must_be_unique_and_precede_ready(self):
        marker = "GENESIS_RUST_ABI_CHECK: OK"
        ready = MARKERS[-1]
        verify_rust_report(marker + "\n" + ready, True)
        verify_rust_report(ready, False)
        for bad in (ready, ready + "\n" + marker, marker + "\n" + marker + "\n" + ready):
            with self.assertRaises(ValueError):
                verify_rust_report(bad, True)
        with self.assertRaises(ValueError):
            verify_rust_report(marker + "\n" + ready, False)

class ProcessTest(unittest.TestCase):
    def test_emulator_failure_keeps_its_diagnostic(self):
        with TemporaryDirectory() as tmp:
            stub = Path(tmp) / "qemu-stub"
            stub.write_text("#!/bin/sh\necho 'QEMU: format rejected' >&2\nexit 7\n")
            stub.chmod(0o700)
            with patch("tools.qemu_smoke.shutil.which", return_value=str(stub)):
                with self.assertRaisesRegex(RuntimeError, r"(?s)exit 7.*QEMU: format rejected"):
                    smoke(Path(tmp) / "genesis.elf", seconds=2)

    def test_emulator_boots_the_iso_not_a_direct_kernel(self):
        with TemporaryDirectory() as tmp:
            iso = Path(tmp) / "genesis image.iso"
            iso.touch()
            stub = Path(tmp) / "qemu-stub"
            body = """#!/bin/sh
while [ "$#" -gt 0 ]; do
    case "$1" in
        -kernel) echo "wrong direct kernel loader" >&2; exit 7 ;;
        -boot) shift; [ "$1" = d ] || exit 8; boot=1 ;;
        -cdrom) shift; [ "$1" = "$GENESIS_TEST_ISO" ] || exit 9; cdrom=1 ;;
    esac
    shift
done
[ "$boot" = 1 ] && [ "$cdrom" = 1 ] || exit 10
echo 'GENESIS_CPU_VENDOR: AuthenticAMD'
echo 'GENESIS_CPU_SIGNATURE: 15.107.1'
echo 'GENESIS_MEMORY_MAP_ENTRIES: 7'
echo 'GENESIS_MEMORY_MAP_USABLE_BYTES: 267910144'
"""
            stub.write_text(body + "".join(f"echo '{marker}'\n" for marker in MARKERS))
            stub.chmod(0o700)
            with patch("tools.qemu_smoke.shutil.which", return_value=str(stub)), patch.dict(
                "os.environ", GENESIS_TEST_ISO=str(iso)
            ):
                self.assertIn(MARKERS[-1], smoke(iso, seconds=2))

if __name__ == "__main__":
    unittest.main()
