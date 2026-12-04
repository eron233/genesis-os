import unittest
from tools.qemu_unsupported_cpu import MARKER, verify_rejection

class UnsupportedCpuTest(unittest.TestCase):
    def test_exact_rejection_at_boot_without_kernel_entry(self):
        verify_rejection(MARKER + "\r\n")
        for output in ("", MARKER + "\n" + MARKER, MARKER + "\nGENESIS_BOOT_STAGE0: x86_64"):
            with self.subTest(output=output), self.assertRaises(ValueError):
                verify_rejection(output)
