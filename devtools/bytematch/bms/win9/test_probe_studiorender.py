from pathlib import Path
import unittest
from unittest.mock import Mock, patch

import probe_studiorender as probe


class ProbeTest(unittest.TestCase):
    def test_import_diagnostic_counts_slots_and_references_separately(self):
        original = {0x10001010: (b"USER32.dll", b"GetWindowLongW")}
        rebuilt = {0x10001020: original[0x10001010]}
        left = b"\x10\x10\x00\x10" * 2
        right = b"\x20\x10\x00\x10" * 2
        self.assertEqual(probe.moved_imports(left, right, 0x1000, {0x1000, 0x1004}, original, rebuilt),
                         ({b"USER32.dll": 2}, 1, 0))
        self.assertEqual(probe.moved_imports(left, right + b"x", 0x1000, {0x1000}, original, rebuilt),
                         ({b"USER32.dll": 1}, 1, 2))

    def test_import_diagnostic_requires_dll_and_function(self):
        for target in ((b"other.dll", b"Foo"), (b"test.dll", b"Bar")):
            self.assertEqual(probe.moved_imports(b"\x01\0\0\0", b"\x02\0\0\0", 0, {0},
                                                 {1: (b"test.dll", b"Foo")}, {2: target}), ({}, 0, 1))

    def test_serial_options(self):
        for tool, args, flag in (("cl", ["/c", "unit.cpp"], "/cgthreads1"),
                                 ("cl", ["/TP", "LzmaEnc.c"], "/cgthreads1"),
                                 ("link", ["unit.obj"], "/CGTHREADS:1")):
            invoke = Mock(return_value=(0, 1))
            probe.serial_run("studiorender", tool, args, "log", invoke)
            invoke.assert_called_once_with("studiorender", tool, [flag, *args], "log")

    def test_reject_parallel_or_multiple_sources(self):
        invoke = Mock()
        for args in (["/MP", "one.cpp"], ["/mp2", "one.cpp"], ["one.cpp", "two.cpp"],
                     ["one.cpp", "two.c"], ["one.c", "two.c"], []):
            with self.assertRaises(ValueError):
                probe.serial_run("studiorender", "cl", args, "log", invoke)
        invoke.assert_not_called()

    def test_missing_dependency_stops_before_build(self):
        with patch.object(Path, "is_file", return_value=False), patch.object(probe.build.Builder, "build") as run:
            with self.assertRaises(FileNotFoundError):
                probe.Probe(None).build("tier2", dep=True)
            run.assert_not_called()

    def test_failed_compiler_stops_before_link(self):
        with self.assertRaises(RuntimeError):
            probe.serial_run("studiorender", "cl", ["one.cpp"], "log", Mock(return_value=(2, 1)))
