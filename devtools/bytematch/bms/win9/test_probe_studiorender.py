from pathlib import Path
import unittest
from unittest.mock import Mock, patch

import probe_studiorender as probe


class ProbeTest(unittest.TestCase):
    def test_serial_options(self):
        for tool, args, flag in (("cl", ["/c", "unit.cpp"], "/cgthreads1"),
                                 ("link", ["unit.obj"], "/CGTHREADS:1")):
            invoke = Mock(return_value=(0, 1))
            probe.serial_run("studiorender", tool, args, "log", invoke)
            invoke.assert_called_once_with("studiorender", tool, [flag, *args], "log")

    def test_reject_parallel_or_multiple_sources(self):
        invoke = Mock()
        for args in (["/MP", "one.cpp"], ["/mp2", "one.cpp"], ["one.cpp", "two.cpp"], []):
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
