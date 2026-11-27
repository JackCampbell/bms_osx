#!/usr/bin/env python3
"""Stage a fresh game directory with native binaries and retail content links."""
import argparse
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile

from bms_darwin import STEAMWORKS_DYLIB, WORK_ROOT

DEPOTS = Path('/Volumes/Expansion/mac-ports/blackmesa-depot/depots')
BINARY_EXT = re.compile(r'\.(?:so|dll|dylib|exe|a|o|dbg)(?:\.|$)', re.I)
MACHO = {bytes.fromhex(x) for x in
         ('feedface', 'cefaedfe', 'feedfacf', 'cffaedfe', 'cafebabe', 'bebafeca',
          'cafebabf', 'bfbafeca')}


def content_links(source, target):
    for entry in source.iterdir():
        dest = target / entry.name
        if entry.is_symlink():
            raise ValueError(f'Unexpected symlink in retail tree: {entry}')
        if entry.is_dir():
            if entry.name in ('thirdparty', '.DepotDownloader'):
                continue
            dest.mkdir(exist_ok=True)
            content_links(entry, dest)
        elif entry.is_file() and not BINARY_EXT.search(entry.name):
            # A VPK data chunk starts with whatever file was packed first, so its
            # leading bytes say nothing about the chunk itself.
            if entry.suffix.lower() != '.vpk':
                with entry.open('rb') as stream:
                    magic = stream.read(4)
                if magic in MACHO or magic == b'\x7fELF' or magic.startswith(b'MZ'):
                    continue
            if entry.name.lower() in ('config.cfg', 'server.cfg', 'video.txt', 'videodefaults.txt',
                                      'userconfig.cfg', 'voice_ban.dt', 'gamestate.txt') or entry.name.endswith('.cache'):
                shutil.copy2(entry, dest)
                dest.chmod(dest.stat().st_mode | stat.S_IWUSR)
            else:
                dest.symlink_to(entry)


def verify_macho(path, arch):
    subprocess.run(['lipo', str(path), '-verify_arch', arch], check=True)


def stage_qt(source, target, arch):
    verify_macho(source / 'lib/QtCore.framework/QtCore', arch)
    verify_macho(source / 'plugins/platforms/libqcocoa.dylib', arch)
    target.mkdir(parents=True)
    for directory in ('lib', 'plugins', 'qml'):
        (target / directory).symlink_to((source / directory).resolve(strict=True),
                                        target_is_directory=True)


def stage(args):
    build = args.build.resolve(strict=True)
    out = args.out.resolve()
    if not out.is_relative_to(WORK_ROOT.resolve()):
        raise ValueError(f'Stage only under {WORK_ROOT}')
    out.mkdir(parents=True, exist_ok=True)
    game = out / 'game'
    if game.exists() or game.is_symlink():
        raise ValueError(f'{game} already exists. Choose a new output directory.')
    binaries = build / 'game'
    verify_macho(binaries / 'bms_osx', args.arch)
    args.qt = args.qt.resolve(strict=True)

    with tempfile.TemporaryDirectory(prefix='.stage-', dir=out) as temporary:
        target = Path(temporary) / 'game'
        target.mkdir()
        for directory in ('bms', 'hl2', 'platform', 'steam_input'):
            source = args.content / directory
            if not source.is_dir() and directory == 'steam_input':
                continue
            (target / directory).mkdir()
            content_links(source.resolve(strict=True), target / directory)
        shader_cache = target / 'bms/glbaseshaders_osx.cfg'
        shader_cache.unlink(missing_ok=True)
        shutil.copy2(Path(__file__).with_name(shader_cache.name), shader_cache)
        (target / 'bin').mkdir()
        retail_bin = args.retail_bin / 'bin'
        if retail_bin.is_dir():
            content_links(retail_bin.resolve(), target / 'bin')
        for source in binaries.rglob('*'):
            relative = source.relative_to(binaries)
            if not source.is_file() or (source.suffix != '.dylib' and source.name not in ('bms_osx', 'srcds_osx')):
                continue
            verify_macho(source, args.arch)
            dest = target / relative
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, dest)
        steam = target / 'bin/libsteam_api.dylib'
        if args.steam_api or not steam.is_file():
            steam_source = args.steam_api or STEAMWORKS_DYLIB
            verify_macho(steam_source, args.arch)
            shutil.copy2(steam_source, steam)
            subprocess.run(['install_name_tool', '-id', '@rpath/libsteam_api.dylib', str(steam)], check=True)
            subprocess.run(['codesign', '--force', '--sign', '-', str(steam)], check=True)
        stage_qt(args.qt, target / 'bin/thirdparty/qt5', args.arch)
        shutil.copy2(Path(__file__).with_name('run.sh'), target / 'run.sh')
        (target / 'steam_appid.txt').write_text('362890\n')
        target.rename(game)
    print(game)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path, help='configured Waf output directory')
    parser.add_argument('out', type=Path, help='parent of the new game directory')
    parser.add_argument('--arch', default='arm64', choices=('arm64', 'x86_64'))
    parser.add_argument('--content', type=Path, default=DEPOTS / '362891/26768221')
    parser.add_argument('--retail-bin', type=Path, default=DEPOTS / '362892/26713286',
                        help='depot for loose bin configuration files')
    parser.add_argument('--steam-api', type=Path, help='override the built Steamworks dylib')
    parser.add_argument('--qt', type=Path, default=Path('/opt/homebrew/opt/qt@5'))
    args = parser.parse_args()
    try:
        stage(args)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'{error}\n')


if __name__ == '__main__':
    main()
