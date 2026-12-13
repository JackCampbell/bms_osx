#!/usr/bin/env python3
"""Stage the macOS game or install its runtime into an existing Black Mesa folder."""
import argparse
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile

from bms_darwin import STEAMWORKS_DYLIB
from bundle import bundle as write_app
from bundle import vendor_into_game

DEPOTS = Path('/Volumes/Expansion/mac-ports/blackmesa-depot/depots')
MAC_SHADER_CACHE = Path(__file__).with_name('glbaseshaders_osx.cfg')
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


def game_binaries(build):
    """Accept a Waf output directory or an already-staged game directory."""
    nested = build / 'game'
    if (nested / 'bms_osx').is_file():
        return nested
    if (build / 'bms_osx').is_file():
        return build
    raise ValueError(f'No bms_osx under {build}')


def copy_retail_script(source, dest):
    shutil.copy2(source, dest)
    dest.chmod(dest.stat().st_mode | stat.S_IXUSR | stat.S_IXGRP | stat.S_IXOTH)


# The retail bms.sh sets only the library path on Darwin. The macOS build's Qt UI needs fontconfig's config and
# libcurl needs a CA bundle, which players had to pass by hand; a Steam launch could not. Set them unless the
# environment already does. Applying it again changes nothing; a bms.sh without the anchor is refused.
BMS_SH_ANCHOR = '   export DYLD_LIBRARY_PATH="${GAMEROOT}"/bin:$DYLD_LIBRARY_PATH\n'
BMS_SH_ENV = ('   # Qt fonts and HTTPS certificates for the macOS build (only when not already set)\n'
              '   export FONTCONFIG_FILE="${FONTCONFIG_FILE:-${GAMEROOT}/fonts.conf}"\n'
              '   export SSL_CERT_FILE="${SSL_CERT_FILE:-/etc/ssl/cert.pem}"\n')


def patch_bms_sh(path):
    text = path.read_text()
    if BMS_SH_ANCHOR + BMS_SH_ENV in text:
        return
    # The Darwin branch's DYLD_LIBRARY_PATH line (the Linux branch sets LD_LIBRARY_PATH).
    if text.count(BMS_SH_ANCHOR) != 1:
        raise ValueError(f'{path}: no Darwin library-path line to add FONTCONFIG_FILE and SSL_CERT_FILE after '
                         '(retail bms.sh changed?)')
    text = text.replace(BMS_SH_ANCHOR, BMS_SH_ANCHOR + BMS_SH_ENV)
    path.chmod(path.stat().st_mode | stat.S_IWUSR)     # the copy keeps the read-only depot file's mode
    path.write_text(text)


def check_metal(binaries, unchecked):
    """tometal's shipped libraries and pipeline list must come from git and match this tree (metal/shipped.py)."""
    if not any(binaries.glob('tometal_shaders.*.metallib')) and not (binaries / 'tometal_pipelines.bin').exists():
        return
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'metal'))
    import shipped
    problems = shipped.check(Path(__file__).resolve().parents[5], binaries)
    for problem in problems:
        print(f'stage.py: Metal: {problem}', file=sys.stderr)
    if problems and not unchecked:
        raise ValueError('The Metal shader libraries or pipeline list do not match this tree; rebuild them with waf '
                         '(or pass --unchecked-metal for an experiment)')


def stage_binaries(binaries, target, qt, arch, steam_api=None, deps=None):
    for source in binaries.rglob('*'):
        relative = source.relative_to(binaries)
        if 'thirdparty' in relative.parts:
            continue
        if source.is_file() and (source.suffix in ('.metallib', '.metalarchive') or source.name in ('tometal_pipelines.bin', 'tometal_maprecipes.bin', 'tometal_shipped.json')):
            # tometal's prebuilt shaders and pipeline list (-metal), see build/wscript.
            dest = target / relative
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, dest)
            continue
        if not source.is_file() or (source.suffix != '.dylib' and source.name not in ('bms_osx', 'srcds_osx')):
            continue
        verify_macho(source, arch)
        dest = target / relative
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, dest)
    steam = target / 'bin/libsteam_api.dylib'
    if steam_api or not steam.is_file():
        steam_source = steam_api or STEAMWORKS_DYLIB
        verify_macho(steam_source, arch)
        shutil.copy2(steam_source, steam)
        subprocess.run(['install_name_tool', '-id', '@rpath/libsteam_api.dylib', str(steam)], check=True)
    vendor_into_game(target, qt, arch, deps)


def stage_runtime(build, target, qt, *, server=False, arch='arm64'):
    """Package only Mac files. Both Windows and Linux content installs can use them."""
    mac = Path(__file__).resolve().parent.parent
    if server:
        stage_binaries(build / 'game', target, None, arch)
        copy_retail_script(mac / 'install/srcds_mac.sh', target / 'srcds_mac.sh')
        return
    binaries = game_binaries(build)
    stage_binaries(binaries, target, qt.resolve(strict=True), arch)
    shutil.copy2(MAC_SHADER_CACHE, target / 'bms' / MAC_SHADER_CACHE.name)
    copy_retail_script(mac / 'install/bms_mac.sh', target / 'bms_mac.sh')


def stage(args):
    build = args.build.resolve(strict=True)
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    game = out / 'game'
    if game.exists() or game.is_symlink():
        raise ValueError(f'{game} already exists. Choose a new output directory.')
    if args.app and args.arch != 'arm64':
        raise ValueError('--app packages arm64 only')
    binaries = game_binaries(build)
    verify_macho(binaries / 'bms_osx', args.arch)
    check_metal(binaries / 'bin', args.unchecked_metal)
    args.deps = args.deps.resolve(strict=True) if args.deps else None
    args.qt = (args.qt or (args.deps / 'qt@5' if args.deps else Path('/opt/homebrew/opt/qt@5'))).resolve(strict=True)
    shader_cache = args.shader_cache.resolve(strict=True)
    retail_sh = args.retail_bin / 'bms.sh'
    if not retail_sh.is_file():
        raise ValueError(f'Missing retail bms.sh at {retail_sh}')

    with tempfile.TemporaryDirectory(prefix='.stage-', dir=out) as temporary:
        target = Path(temporary) / 'game'
        target.mkdir()
        for directory in ('bms', 'hl2', 'platform', 'steam_input'):
            source = args.content / directory
            if not source.is_dir() and directory == 'steam_input':
                continue
            (target / directory).mkdir()
            content_links(source.resolve(strict=True), target / directory)
        staged_cache = target / 'bms' / MAC_SHADER_CACHE.name
        staged_cache.unlink(missing_ok=True)
        shutil.copy2(shader_cache, staged_cache)
        (target / 'bin').mkdir()
        retail_bin = args.retail_bin / 'bin'
        if retail_bin.is_dir():
            content_links(retail_bin.resolve(), target / 'bin')
        stage_binaries(binaries, target, args.qt, args.arch, args.steam_api, args.deps)
        copy_retail_script(retail_sh, target / 'bms.sh')
        patch_bms_sh(target / 'bms.sh')
        (target / 'steam_appid.txt').write_text('362890\n')
        target.rename(game)
    print(game)
    if args.app:
        write_app(argparse.Namespace(
            arm_game=game,
            qt_arm=args.qt,
            content=args.content,
            out=out,
        ))


def install(staged, destination, unchecked_metal=False, *, runtime_only=False, server=False):
    source = staged.resolve(strict=True)
    if not server:
        source = game_binaries(source).resolve()
        check_metal(source / 'bin', unchecked_metal)
    game = destination.resolve(strict=True)
    if source == game or source in game.parents or game in source.parents:
        raise ValueError('The stage and install folder must be separate')
    if not (game / 'bms/gameinfo.txt').is_file() or not all(
            (game / name).is_dir() for name in ('hl2', 'platform')):
        raise ValueError(f'Expected an existing Black Mesa installation at {game}')

    qt = Path('bin/thirdparty/qt5')
    if server:
        files = [Path('srcds_osx'), Path('srcds_mac.sh')]
        required = ['bin/dedicated_srv.dylib', 'bin/engine_srv.dylib', 'bms/bin/server_srv.dylib']
    else:
        files = [Path(name) for name in (
            'bms_osx', 'srcds_osx', 'qt.conf', 'fonts.conf', f'bms/{MAC_SHADER_CACHE.name}',
            'bms_mac.sh' if runtime_only else 'bms.sh')]
        required = ['bin/launcher.dylib', 'bms/bin/client.dylib', 'bms/bin/server.dylib',
                    'bin/ServerBrowser.dylib']
    for path in [*files, *required]:
        if not (source / path).is_file():
            raise ValueError(f'Missing staged file: {source / path}')
    if not server and not runtime_only:
        patch_bms_sh(source / 'bms.sh')
    if not server and not (source / qt).is_dir():
        raise ValueError(f'Missing staged Qt runtime: {source / qt}')

    directories = [game, game / 'bms', game / 'bms/bin', game / 'bin']
    if not server:
        directories.extend([game / qt.parent, game / qt])
    for path in directories:
        if path.is_symlink() or (path.exists() and
                                 (not path.is_dir() or not os.access(path, os.W_OK | os.X_OK))):
            raise ValueError(f'Expected a writable, non-symlink directory at {path}')
    for directory in ('bin', 'bms/bin'):
        files.extend(path.relative_to(source) for path in (source / directory).glob('*.dylib')
                     if path.is_file())
    # Keep a user-supplied native Steam API, including symlinks. Windows DLLs
    # and Linux shared objects are never in the Mac file list.
    api = Path('bin/libsteam_api.dylib')
    if os.path.lexists(game / api) and api in files:
        files.remove(api)
    # Metal (-metal or the Renderer option): shipped shader libraries, pipeline list. BlackMesaUI adds the Video
    # options' Renderer row to the retail page as it loads it; earlier stages installed a frozen copy of that page
    # with the row, which would hide Steam's updates to it: remove that copy (only ours: it names the row's cvar).
    if not server:
        files.append(qt)
        files.extend(path.relative_to(source) for path in (source / 'bin').glob('tometal_*') if path.is_file())
        old_override = game / 'bms/custom/zz_macport/ui/themes/default/routeview-video.qml'
        if old_override.is_file() and not old_override.is_symlink() and 'mat_renderer_mac' in old_override.read_text(errors='replace'):
            old_override.unlink()
    # Merge the Qt tree and preserve its relative framework links. Replace files
    # by rename so a read-only launcher or a hard link can be overlaid safely.
    subprocess.run(['rsync', '-rlptRI', '--no-implied-dirs', '--safe-links',
                    *map(str, files), f'{game}/'], cwd=source, check=True)
    # Never copy a test stage's app ID or overwrite the player's configuration.
    if not server and not runtime_only and not os.path.lexists(game / 'steam_appid.txt'):
        (game / 'steam_appid.txt').write_text('362890\n')
    print(game)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path, help='Waf output directory or an existing game directory')
    parser.add_argument('out', type=Path, nargs='?', help='parent of the new game directory')
    parser.add_argument('--install', metavar='BLACK_MESA', type=Path,
                        help='install from a staged game into an existing Black Mesa folder')
    parser.add_argument('--arch', default='arm64', choices=('arm64', 'x86_64'))
    parser.add_argument('--content', type=Path, default=DEPOTS / '362891/26768221')
    parser.add_argument('--retail-bin', type=Path, default=DEPOTS / '362892/26713286',
                        help='depot that contains retail bms.sh and loose bin files')
    parser.add_argument('--steam-api', type=Path, help='override the built Steamworks dylib')
    parser.add_argument('--shader-cache', type=Path, default=MAC_SHADER_CACHE,
                        help='macOS factory shader cache to stage for warm-up tests')
    parser.add_argument('--qt', type=Path, help='Qt 5.15 prefix (default: --deps/qt@5, else Homebrew qt@5)')
    parser.add_argument('--deps', type=Path,
                        help='dependency prefix for --arch x86_64 (build_intel_deps.sh), searched before Homebrew')
    parser.add_argument('--unchecked-metal', action='store_true',
                        help='stage Metal shader libraries that fail metal/shipped.py check (experiments only)')
    parser.add_argument('--app', action='store_true',
                        help='also write Black Mesa.app next to the game (optional, untested beyond building)')
    args = parser.parse_args()
    if (args.out is None) == (args.install is None):
        parser.error('provide either a staging output directory or --install BLACK_MESA')
    try:
        if args.install is not None:
            install(args.build, args.install, args.unchecked_metal)
        else:
            stage(args)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'{error}\n')


if __name__ == '__main__':
    main()
