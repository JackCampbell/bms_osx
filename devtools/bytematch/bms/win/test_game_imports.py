"""Exercise import library selection without loading a DLL or starting Wine."""
import os
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import build


class GameImportsTest(unittest.TestCase):
    def setUp(self):
        td = tempfile.TemporaryDirectory()
        self.addCleanup(td.cleanup)
        root = Path(td.name)
        self.game = root / 'Black Mesa'
        self.src = root / 'source'
        self.dll = self.game / 'bin/steam_api.dll'
        self.dll.parent.mkdir(parents=True)
        self.dll.touch()
        self.destination = self.src / 'test/Release/steam_api.lib'
        self.enterContext(patch.dict(os.environ, BMS_GAME_DIR=str(self.game)))
        self.enterContext(patch.multiple(build, REPO=str(self.src), DEPOT=str(self.game)))
        self.pe = self.enterContext(patch('pefile.PE')).return_value.__enter__.return_value
        self.pe.FILE_HEADER.Machine = 0x14c
        self.exports = [SimpleNamespace(name=b'SteamAPI_Init')]
        self.pe.DIRECTORY_ENTRY_EXPORT.symbols = self.exports

    def generate(self):
        return build.game_import_lib('bin/steam_api.dll', 'test/Release')

    def test_refresh_exports_and_preserve_last_successful_build(self):
        def compile_lib(proj, tool, args, log):
            self.assertEqual((proj, tool), ('test', 'lib'))
            self.assertIn('/MACHINE:X86', args)
            definition, output = [self.src / proj / arg.split(':', 1)[1].replace('\\', '/')
                                  for arg in args[-2:]]
            output.write_bytes(definition.read_bytes())
            return 0, 0

        with patch.object(build, 'run_in', side_effect=compile_lib) as compiler:
            self.assertEqual(self.generate(), 'test/Release/steam_api.lib')
            self.generate()
            compiler.assert_called_once()
            self.exports.append(SimpleNamespace(name=b'SteamAPI_Shutdown'))
            self.generate()
            self.assertEqual(compiler.call_count, 2)
        self.assertIn('SteamAPI_Shutdown', self.destination.read_text())
        self.exports.pop()
        with patch.object(build, 'run_in', return_value=(1, 0)), self.assertRaises(RuntimeError):
            self.generate()
        self.assertIn('SteamAPI_Shutdown', self.destination.read_text())
        self.assertEqual(list(self.dll.parent.iterdir()), [self.dll])

    def test_no_fallback_to_unrelated_cached_import(self):
        self.destination.parent.mkdir(parents=True)
        self.destination.touch()
        self.pe.FILE_HEADER.Machine = 0x8664
        with self.assertRaisesRegex(ValueError, '32-bit'):
            self.generate()
        self.dll.unlink()
        with self.assertRaisesRegex(FileNotFoundError, 'BMS_GAME_DIR'):
            self.generate()
        with patch.dict(os.environ, BMS_GAME_DIR=''):
            self.assertEqual(self.generate(), 'test/Release/steam_api.lib')
