"""Exercise both launch paths in a temporary directory without starting Steam."""
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
installer = runpy.run_path(str(HERE.parents[4] / 'install-macos.py'))
tool = runpy.run_path(str(HERE / 'notproton_tool.py'))


class LaunchTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.home = Path(folder.name).resolve()
        self.env = {'HOME': str(self.home), 'PATH': '/usr/bin:/bin'}
        self.game = self.home / 'Black Mesa'
        self.game.mkdir()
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

    def test_offline_is_explicit(self):
        emulator = self.game / 'bin/offline/libsteam_api.dylib'
        with self.assertRaises(subprocess.CalledProcessError):
            self.launch(self.launcher, '--offline')
        self.assertFalse(self.output.exists())
        emulator.parent.mkdir(parents=True)
        emulator.touch()
        self.assertEqual(self.launch(self.launcher, '--offline', '-metal'),
                         [f'{emulator.parent}:{self.game}/bin', '362890', '-game', 'bms', '-metal'])
        self.assertEqual(self.launch(self.launcher)[0], str(self.game / 'bin'))

    def test_steam_play(self):
        tool['install'](self.home / 'tools')
        run = self.home / 'tools/blackmesa_native/run'
        self.assertEqual(self.launch(run, 'waitforexitandrun', self.game / 'bms.exe',
                                     '-disabledxvk', '-forceuid3d9', '-windowed'),
                         [str(self.game / 'bin'), '362890', '-game', 'bms', '-windowed'])

    def test_preserve_depot_and_saves(self):
        for directory in ('bms/save', 'hl2', 'platform', 'bin'):
            (self.game / directory).mkdir(parents=True)
        originals = ['bms/gameinfo.txt', 'bms/save/slot.sav', 'bms.sh', 'bin/BlackMesaUI.dll', 'steam_appid.txt']
        for name in originals:
            (self.game / name).write_text('original')
        runtime = self.home / 'runtime'
        (runtime / 'bin/thirdparty/qt5').mkdir(parents=True)
        for name in ('bms_osx', 'srcds_osx', 'fonts.conf', 'qt.conf', 'bms_mac.sh', 'bms/glbaseshaders_osx.cfg',
                     'bin/launcher.dylib', 'bms/bin/client.dylib', 'bin/libsteam_api.dylib',
                     'bin/offline/libsteam_api.dylib'):
            path = runtime / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(name)
        for _ in range(2):
            installer['stage'].install(runtime, self.game, runtime_only=True)
            for name in originals:
                self.assertEqual((self.game / name).read_text(), 'original')
            for name in ('bin/libsteam_api.dylib', 'bin/offline/libsteam_api.dylib'):
                self.assertEqual((self.game / name).read_text(), name)


if __name__ == '__main__':
    unittest.main()
