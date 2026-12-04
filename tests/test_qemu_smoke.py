import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch
from tools.qemu_smoke import MARKERS, smoke, verify_markers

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
"""
            stub.write_text(body + "".join(f"echo '{marker}'\n" for marker in MARKERS))
            stub.chmod(0o700)
            with patch("tools.qemu_smoke.shutil.which", return_value=str(stub)), patch.dict(
                "os.environ", GENESIS_TEST_ISO=str(iso)
            ):
                self.assertIn(MARKERS[-1], smoke(iso, seconds=2))

if __name__ == "__main__":
    unittest.main()
