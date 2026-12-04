import struct
import unittest

from tools.qemu_footprint import elf_load_span, verify_footprint


class FootprintTest(unittest.TestCase):
    def test_extracts_pages_including_non_file_backed_memory(self):
        blob = bytearray(64 + 56 * 2)
        blob[:6] = b"\x7fELF\x02\x01"
        struct.pack_into("<Q", blob, 32, 64)
        struct.pack_into("<HH", blob, 54, 56, 2)
        struct.pack_into("<IIQQQQQQ", blob, 64, 1, 5, 0, 0x100123, 0x100123, 10, 10, 4096)
        struct.pack_into("<IIQQQQQQ", blob, 120, 1, 6, 0, 0x102000, 0x102000, 0, 0x2101, 4096)
        self.assertEqual(elf_load_span(blob), (0x100000, 0x105000))
        with self.assertRaises(ValueError):
            elf_load_span(blob[:-1])
        struct.pack_into("<Q", blob, 120 + 24, 1 << 30)
        with self.assertRaises(ValueError):
            elf_load_span(blob)

    def test_requires_one_exact_range(self):
        line = "GENESIS_IMAGE_RANGE: 0x0000000000100000 0x0000000000105000\n"
        verify_footprint(line, (0x100000, 0x105000))
        for output in ("", line * 2, line.replace("105000", "104000")):
            with self.subTest(output=output), self.assertRaises(ValueError):
                verify_footprint(output, (0x100000, 0x105000))
