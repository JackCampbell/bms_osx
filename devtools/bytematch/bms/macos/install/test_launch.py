"""Exercise both launch paths in a temporary directory without starting Steam."""
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
installer = runpy.run_path(str(HERE.parents[4] / 'install-macos.py'))
tool = runpy.run_path(str(HERE / 'notproton_tool.py'))


class LaunchTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.home = Path(folder.name).resolve()
        self.env = {'HOME': str(self.home), 'PATH': '/usr/bin:/bin'}
        self.game = self.home / 'Steam Library/steamapps/common/Black Mesa'
        self.game.mkdir(parents=True)
        self.launcher = self.game / 'bms_mac.sh'
        shutil.copyfile(HERE / 'bms_mac.sh', self.launcher)
        self.launcher.chmod(0o755)
        self.output = self.game / 'result'
        exe = self.game / 'bms_osx'
        # A second /bin/bash would strip DYLD_* under macOS System Integrity Protection.
        exe.write_text(f"#!{sys.executable}\n" + """import os, sys
with open('result', 'w') as output:
    print(os.environ['DYLD_LIBRARY_PATH'], os.environ['SteamAppId'], *sys.argv[1:], sep='\\n', file=output)
""")
        exe.chmod(0o755)

    def launch(self, *args):
        subprocess.run(args, env=self.env, cwd=self.home, check=True, capture_output=True)
        return self.output.read_text().splitlines()

    def test_steam_default_and_mod(self):
        self.assertEqual(self.launch(self.launcher), [str(self.game / 'bin'), '362890', '-game', 'bms'])
        self.assertEqual(self.launch(self.launcher, '-game', 'custom mod')[2:], ['-game', 'custom mod'])

    def test_workshop_game(self):
        tool['install'](self.home / 'tools')
        run = self.home / 'tools/blackmesa_native/run'
        self.env.update(SteamAppId='362890', STEAM_COMPAT_INSTALL_PATH=str(self.game))
        mod = self.game.parents[1] / 'workshop/content/362890/2424633574/bshift'
        mod.mkdir(parents=True)
        (mod / 'gameinfo.txt').touch()
        args = [run, 'waitforexitandrun', self.game / 'bms.exe', '-steam', '-disabledxvk',
                '-game', 'bms', '-game', 'bshift', '-metal']
        self.assertEqual(self.launch(*args)[2:], ['-game', str(mod), '-steam', '-metal'])
        (self.game / 'bshift').mkdir()
        (self.game / 'bshift/gameinfo.txt').touch()
        self.assertEqual(self.launch(*args)[2:], ['-game', 'bshift', '-steam', '-metal'])
        self.assertEqual(self.launch(*args[:-3], '-game', str(mod))[2:], ['-game', str(mod), '-steam'])

    def test_missing_mod_does_not_start_base_game(self):
        for args in [('-game',), ('-game', 'bshift'), ('-game', '-metal')]:
            with self.assertRaises(subprocess.CalledProcessError):
                self.launch(self.launcher, *args)
        self.assertFalse(self.output.exists())

    def test_steam_play(self):
        tool['install'](self.home / 'tools')
        run = self.home / 'tools/blackmesa_native/run'
        self.assertEqual(self.launch(run, 'waitforexitandrun', self.game / 'bms.exe',
                                     '-disabledxvk', '-forceuid3d9', '-windowed'),
                         [str(self.game / 'bin'), '362890', '-game', 'bms', '-windowed'])

    @unittest.skipUnless(sys.platform == 'darwin', 'developer installer uses macOS clonefile')
    def test_developer_upgrade_keeps_local_steam_files(self):
        stage = self.home / 'old-stage'
        paths = ['bin/libsteam_api.dylib', 'bin/offline/libsteam_api.dylib', 'steam_appid.txt']
        for rel in paths:
            for folder in (self.game, stage):
                (folder / rel).parent.mkdir(parents=True, exist_ok=True)
                (folder / rel).write_text(folder.name)
        (self.game / '.bms_mac_files').write_text('\n'.join(paths))
        with patch.object(sys, 'path', [str(HERE), *sys.path]):
            plan = runpy.run_path(str(HERE / 'install.py'))['plan']
            with patch.dict(plan.__globals__, depot_paths=lambda: {}):
                self.assertEqual(plan(stage, self.game)[:3], ({}, [], []))
                for rel in paths:
                    (stage / rel).unlink()
                self.assertEqual(plan(stage, self.game)[:3], ({}, [], []))

    def test_preserve_depot_and_saves(self):
        for directory in ('bms/save', 'hl2', 'platform', 'bin'):
            (self.game / directory).mkdir(parents=True)
        originals = ['bms/gameinfo.txt', 'bms/save/slot.sav', 'bms.sh', 'bin/BlackMesaUI.dll', 'steam_appid.txt',
                     'bin/steam_api.dll', 'bin/libsteam_api.so', 'bin/steam_settings/config.ini']
        for name in originals:
            (self.game / name).parent.mkdir(exist_ok=True)
            (self.game / name).write_text('original')
        runtime = self.home / 'runtime'
        (runtime / 'bin/thirdparty/qt5').mkdir(parents=True)
        (runtime / 'bin/offline').mkdir()
        (runtime / 'bin/offline/libsteam_api.dylib').touch()
        for name in ('bms_osx', 'srcds_osx', 'fonts.conf', 'qt.conf', 'bms_mac.sh', 'bms/glbaseshaders_osx.cfg',
                     'bin/launcher.dylib', 'bms/bin/client.dylib', 'bin/libsteam_api.dylib'):
            path = runtime / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(name)
        api = self.game / 'bin/libsteam_api.dylib'
        for attempt in range(3):
            installer['stage'].install(runtime, self.game, runtime_only=True)
            for name in originals:
                self.assertEqual((self.game / name).read_text(), 'original')
            self.assertFalse((self.game / 'bin/offline').exists())
            self.assertEqual(api.read_text(), 'bin/libsteam_api.dylib' if attempt == 0 else 'custom')
            if attempt == 0:
                api.write_text('custom')
            elif attempt == 1:
                api.rename(api.with_name('supplied.dylib'))
                api.symlink_to('supplied.dylib')
        self.assertTrue(api.is_symlink())


if __name__ == '__main__':
    unittest.main()
