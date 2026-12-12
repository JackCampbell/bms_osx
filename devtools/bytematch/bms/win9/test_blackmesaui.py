"""Check the Qt build plan and import diagnostics without Wine."""
from pathlib import Path, PureWindowsPath
from types import SimpleNamespace
import tempfile
import unittest
from unittest.mock import Mock, patch

import blackmesaui as ui
import probe_blackmesaui as probe
from probe_studiorender import ROOT


class BlackMesaUITest(unittest.TestCase):
    def test_serial_project_and_link_order(self):
        src = ROOT / "blackmesaui"
        self.assertCountEqual(ui.SOURCES, (p.stem for p in src.glob("*.cpp")))
        with tempfile.TemporaryDirectory() as directory:
            builder = Mock(REPO=directory, DEPOT=directory)
            builder.run_in.return_value = (0, 0)
            builder.winpath.side_effect = str
            (Path(directory) / "blackmesaui/Release").mkdir(parents=True)
            with patch.object(ui, "generate"), patch.object(ui, "import_defs", return_value=""), \
                    patch.object(ui.subprocess, "check_output", return_value=""):
                ui.build(builder)
        calls = builder.run_in.call_args_list
        compiles = [call.args[2] for call in calls if call.args[1] == "cl"]
        self.assertEqual(len(compiles), 12)
        for args in compiles:
            self.assertIn("/cgthreads1", args)
            self.assertFalse(any(a.lower().startswith("/mp") for a in args))
            self.assertEqual(sum(a.endswith(".cpp") for a in args), 1)
        self.assertEqual([args[-1] for args in compiles if "/Zc:inline" not in args],
                         [r"Release\moc_BlackMesaUINetworkAccessManager.cpp"])
        self.assertEqual(calls[-1].args[1], "link")
        args = calls[-1].args[2]
        self.assertIn("/CGTHREADS:1", args)
        self.assertIn("/OPT:ICF", args)
        objects = [PureWindowsPath(a).stem for a in args if a.endswith(".obj")]
        self.assertEqual(objects, [PureWindowsPath(c[-1]).stem for c in compiles])
        self.assertEqual(objects[:3], ["BlackMesaUI", "BlackMesaUIRenderer", "BlackMesaUIInstance"])
        self.assertEqual(objects[7:], ["qrc_BlackMesaUI", "moc_BlackMesaUIRenderer",
                                      "moc_BlackMesaUIInstance", "moc_BlackMesaUINetworkAccessManager",
                                      "moc_BlackMesaUIEngineClient"])
        self.assertEqual([PureWindowsPath(a).stem for a in args if a.endswith(".lib")],
                         ["libEGL", "Qt5Quick", "Qt5Svg", "Qt5Gui", "Qt5Qml", "Qt5Network", "Qt5Core"])

    def test_qt_archive_includes_unused_exports_and_distinguishes_data(self):
        with patch.object(ui.pefile, "PE") as load:
            pe = load.return_value.__enter__.return_value
            pe.DIRECTORY_ENTRY_EXPORT.symbols = [
                SimpleNamespace(name=b"?unused@@YAXXZ", address=0x1000),
                SimpleNamespace(name=b"?shared_null@QListData@@2U1@B", address=0x3000),
                SimpleNamespace(name=None, address=0x1010),
            ]
            pe.get_section_by_rva.side_effect = lambda rva: SimpleNamespace(IMAGE_SCN_MEM_EXECUTE=rva < 0x2000)
            result = ui.import_defs(Path("Qt5Core.dll"), set())
        self.assertEqual(result.splitlines(), ["LIBRARY Qt5Core.dll", "EXPORTS",
                                               "    ?unused@@YAXXZ", "    ?shared_null@QListData@@2U1@B DATA"])
        self.assertGreater(load.call_args.kwargs["max_symbol_exports"], 8192)

    def test_egl_retains_only_referenced_stdcall_ordinals(self):
        with patch.object(ui.pefile, "PE") as load:
            pe = load.return_value.__enter__.return_value
            pe.DIRECTORY_ENTRY_EXPORT.symbols = [SimpleNamespace(name=b"eglBindTexImage", ordinal=20),
                                                  SimpleNamespace(name=b"eglBindAPI", ordinal=25)]
            result = ui.import_defs(Path("libEGL.dll"), {"_eglBindTexImage@12"})
        self.assertEqual(result.splitlines(), ["LIBRARY libEGL.dll", "EXPORTS", "    eglBindTexImage@12 @20 NONAME"])

    def test_qt_hints_identify_the_module_and_symbol(self):
        def module(name, hint):
            return SimpleNamespace(dll=name, imports=[SimpleNamespace(name=b"symbol", hint=hint)])

        pe = SimpleNamespace(DIRECTORY_ENTRY_IMPORT=[module(b"Qt5Core.dll", 142),
                                                     module(b"Qt5Quick.dll", 120),
                                                     module(b"KERNEL32.dll", 111)])
        self.assertEqual(probe.qt_hints(pe), {(b"Qt5Core.dll", b"symbol"): 142,
                                              (b"Qt5Quick.dll", b"symbol"): 120})

    def test_relink_uses_existing_libraries(self):
        builder = Mock(REPO="src")
        builder.winpath.side_effect = str
        builder.run_in.return_value = (0, 0)
        ui.link(builder, reuse_libs=True)
        builder.run_in.assert_called_once()
        _, tool, args, _ = builder.run_in.call_args.args
        self.assertEqual(tool, "link")
        self.assertIn("/CGTHREADS:1", args)
        self.assertEqual([PureWindowsPath(a).stem for a in args if a.endswith(".lib")], list(ui.LIBRARIES))

    def test_failed_compile_prevents_link(self):
        with tempfile.TemporaryDirectory() as directory:
            builder = Mock(REPO=directory)
            builder.run_in.return_value = (2, 0)
            (Path(directory) / "blackmesaui/Release").mkdir(parents=True)
            with patch.object(ui, "generate"), self.assertRaisesRegex(RuntimeError, "cl failed"):
                ui.build(builder)
            builder.run_in.assert_called_once()

    def test_imports_distinguish_moved_slots_and_wrong_ordinals(self):
        original = {i: (b"Qt5Core.dll", str(i).encode()) for i in range(520)}
        original[520] = (b"libEGL.dll", 21)
        moved = {**original, 0: original[520], 520: original[0]}
        self.assertEqual(probe.check_imports(original, moved), {b"libEGL.dll": 1, b"Qt5Core.dll": 1})
        for wrong in ((b"libEGL.dll", 20), (b"other.dll", 21), original[0]):
            with self.assertRaises(ValueError):
                probe.check_imports(original, {**original, 520: wrong})
