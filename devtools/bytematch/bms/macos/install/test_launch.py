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

    def test_local_steam_api_avoids_download_and_preserves_link(self):
        resolve = installer['resolve_steam_api']
        installed = self.game / 'bin/libsteam_api.dylib'
        installed.parent.mkdir()
        local = self.home / 'existing steam library'
        installed.symlink_to(local)
        with patch.dict(resolve.__globals__, steam_api=lambda _: self.fail('unexpected download')), \
                patch.object(installer['stage'], 'verify_macho') as verify:
            with self.assertRaisesRegex(ValueError, 'symbolic link'):
                resolve(self.game, self.home, None)
            local.touch()
            self.assertEqual(resolve(self.game, self.home, None), local)
            verify.assert_called_once_with(installed, 'arm64')
            override = self.home / 'another.dylib'
            override.touch()
            self.assertEqual(resolve(self.game, self.home, override), override)
            self.assertTrue(installed.is_symlink())

    def test_steam_api_download_for_first_install(self):
        resolve = installer['resolve_steam_api']
        with patch.dict(resolve.__globals__, steam_api=lambda cache: cache / 'downloaded'):
            self.assertEqual(resolve(self.game, self.home, None), self.home / 'downloaded')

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

    @unittest.skipUnless(sys.platform == 'darwin' and shutil.which('clang') and
                         subprocess.run(['sysctl', '-n', 'hw.optional.arm64'], capture_output=True,
                                        text=True).stdout.strip() == '1', 'needs Apple silicon with Rosetta and clang')
    def test_universal_game_runs_native_slice_from_rosetta(self):
        source = self.home / 'fixture.c'
        source.write_text(r'''#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    FILE *f = fopen("result", "w");
#ifdef __arm64__
    fputs("arm64\n", f);
#else
    fputs("x86_64\n", f);
#endif
    fprintf(f, "%s\n", getenv("DYLD_LIBRARY_PATH") ? getenv("DYLD_LIBRARY_PATH") : "");
    for (int i = 1; i < argc; i++) fprintf(f, "%s\n", argv[i]);
    return fclose(f);
}
''')
        exe = self.game / 'bms_osx'
        subprocess.run(['clang', '-arch', 'arm64', '-arch', 'x86_64', '-o', exe, source], check=True)
        expected = ['arm64', str(self.game / 'bin'), '-game', 'bms']
        self.assertEqual(self.launch(self.launcher), expected)
        self.assertEqual(self.launch('/usr/bin/arch', '-x86_64', '/bin/bash', self.launcher), expected)
        subprocess.run(['clang', '-arch', 'x86_64', '-o', exe, source], check=True)
        self.assertEqual(self.launch('/usr/bin/arch', '-x86_64', '/bin/bash', self.launcher)[0], 'x86_64')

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

    def test_multiplayer_invite(self):
        tool['install'](self.home / 'tools')
        run = self.home / 'tools/blackmesa_native/run'
        self.env.update(SteamAppId='362890', STEAM_COMPAT_INSTALL_PATH=str(self.game))
        args = ['-steam', '+password', 'test password', '+connect', '127.0.0.1:27030']
        self.assertEqual(self.launch(run, 'waitforexitandrun', self.game / 'bms.exe',
                                     '-disabledxvk', *args)[2:], ['-game', 'bms', *args])
        log = (self.home / 'Library/Logs/blackmesa_native.log').read_text()
        self.assertNotIn('test password', log)

    def test_legacy_launcher_gets_one_game(self):
        tool['install'](self.home / 'tools')
        run = self.home / 'tools/blackmesa_native/run'
        self.launcher.write_text('#!/bin/sh\nprintf "%s\\n" "$@" > result\n')
        cmd = [run, 'run', self.game / 'bms.exe', '-steam']
        self.assertEqual(self.launch(*cmd), ['-game', 'bms', '-steam'])
        self.assertEqual(self.launch(*cmd, '-game', 'bshift'), ['-steam', '-game', 'bshift'])

    def test_dedicated_steam_play(self):
        tool['install'](self.home / 'tools')
        run = self.home / 'tools/blackmesa_native/run'
        self.env.update(SteamAppId='346680', STEAM_COMPAT_INSTALL_PATH=str(self.game))
        shutil.copy(HERE / 'srcds_mac.sh', self.game)
        (self.game / 'bms_osx').rename(self.game / 'srcds_osx')
        cmd = [run, 'waitforexitandrun', self.game / 'srcds.exe', '-steam', '-game', 'bms']
        prefix = [str(self.game / 'bin'), '346680', '-console', '-game', 'bms', '-steam']
        self.assertEqual(self.launch(*cmd), prefix + ['+sv_lan', '1', '+map', 'dm_crossfire'])
        self.assertEqual(self.launch(*cmd, '+map', 'dm_bounce', '-port', '27030', '+sv_lan', '0'),
                         prefix + ['-port', '27030', '+sv_lan', '0', '+map', 'dm_bounce'])
        self.output.unlink()
        for app, exe in [('362890', 'srcds.exe'), ('346680', 'bms.exe'), ('440', 'srcds.exe')]:
            self.env['SteamAppId'] = app
            with self.assertRaises(subprocess.CalledProcessError):
                self.launch(run, 'run', exe)
        self.assertFalse(self.output.exists())

    def test_dedicated_install_without_client(self):
        for directory in ('bms/cfg', 'hl2', 'platform', 'bin'):
            (self.game / directory).mkdir(parents=True)
        originals = ['bms/gameinfo.txt', 'bms/cfg/server.cfg', 'steam_appid.txt', 'srcds.exe',
                     'bin/libsteam_api.dylib']
        for name in originals:
            (self.game / name).write_text('original')
        runtime = self.home / 'server'
        for name in ('srcds_osx', 'srcds_mac.sh', 'bin/dedicated_srv.dylib', 'bin/engine_srv.dylib',
                     'bin/libsteam_api.dylib', 'bms/bin/server_srv.dylib'):
            path = runtime / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(name)
        installer['stage'].install(runtime, self.game, server=True)
        for name in originals:
            self.assertEqual((self.game / name).read_text(), 'original')
        self.assertTrue((self.game / 'bms/bin/server_srv.dylib').is_file())
        self.assertFalse((self.game / 'bin/thirdparty').exists())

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
                     'bin/launcher.dylib', 'bms/bin/client.dylib', 'bin/libsteam_api.dylib',
                     'bin/ServerBrowser.dylib', 'bms/bin/server.dylib'):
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
