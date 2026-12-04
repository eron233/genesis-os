import unittest

from tools.qemu_smoke import MARKERS, verify_timer_report


class PitReportTests(unittest.TestCase):
    marker = "GENESIS_PIT_CHECK: OK\r\n"
    sample = "GENESIS_PIT_TICKS: 5\r\n"
    ready = MARKERS[-1] + "\r\n"

    def test_accepts_five_ticks_before_ready(self):
        verify_timer_report(self.sample + self.marker + self.ready, True)

    def test_rejects_missing_wrong_duplicate_or_late_ticks(self):
        for serial in (self.ready, self.sample.replace("5", "4") + self.marker + self.ready,
                       self.sample * 2 + self.marker + self.ready,
                       self.ready + self.sample + self.marker,
                       self.sample + self.marker * 2 + self.ready):
            with self.subTest(serial=serial), self.assertRaises(ValueError):
                verify_timer_report(serial, True)

    def test_default_guest_must_not_probe_the_timer(self):
        verify_timer_report(self.ready, False)
        with self.assertRaises(ValueError):
            verify_timer_report("GENESIS_PIT_WAIT: IRQ0\n" + self.ready, False)
