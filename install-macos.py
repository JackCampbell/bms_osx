#!/usr/bin/env python3
"""Build the macOS runtime for this Mac (Apple silicon or Intel) and install it alongside a Steam copy of Black Mesa."""
import argparse
import hashlib
import os
from pathlib import Path
import platform
import subprocess
import sys
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parent
MAC = ROOT / 'devtools/bytematch/bms/macos'
STEAM = Path.home() / 'Library/Application Support/Steam'
CACHE = Path.home() / 'Library/Caches/bms-macos' / hashlib.sha256(os.fsencode(ROOT)).hexdigest()[:12]
CRATE = 'steamworks-sys-0.9.0'
SHA256 = '3b487041f3605bd8536079fc456c263ee6300a736b00c9bffdeec65328dbe4f3'
# Homebrew's prefix for each architecture's dependencies.
BREW = {'arm64': Path('/opt/homebrew/opt'), 'x86_64': Path('/usr/local/opt')}
sys.dont_write_bytecode = True
sys.path[:0] = [str(ROOT / 'blackmesaui'), str(MAC / 'build')]
import extract_resources
import stage


def steam_api(cache):
    archive = cache / (CRATE + '.crate')
    if not archive.is_file():
        with tempfile.NamedTemporaryFile(dir=cache) as download:
            subprocess.run(['curl', '-fLsS', '--retry', '2', '-o', download.name,
                            f'https://static.crates.io/crates/steamworks-sys/{archive.name}'], check=True)
            payload = download.read()
            if hashlib.sha256(payload).hexdigest() != SHA256:
                raise ValueError('Steamworks download failed its SHA-256 check')
            archive.write_bytes(payload)
    if hashlib.sha256(archive.read_bytes()).hexdigest() != SHA256:
        raise ValueError(f'Invalid Steamworks archive. Remove {archive} and retry.')
    lib = cache / 'libsteam_api.dylib'
    with tarfile.open(archive) as package:
        member = package.extractfile(f'{CRATE}/lib/steam/redistributable_bin/osx/{lib.name}')
        lib.write_bytes(member.read())
    return lib


def game_ui(game):
    for item in ('bms/gameinfo.txt', 'hl2', 'platform', 'bms/bms_sound_vo_english_dir.vpk'):
        if not (game / item).exists():
            raise ValueError(f'Missing {game / item}. Choose the Black Mesa folder with English audio installed.')
    for name in ('BlackMesaUI.dll', 'BlackMesaUI.so'):
        ui = game / 'bin' / name
        if ui.is_file():
            return ui
    raise ValueError(f'Missing BlackMesaUI.dll or BlackMesaUI.so under {game}/bin. Verify the game files.')


def resolve_steam_api(game, cache, steam, arch='arm64'):
    installed = game / 'bin/libsteam_api.dylib'
    if os.path.lexists(installed):
        # The installer preserves this library, so it must also work at launch.
        if not installed.is_file():
            raise ValueError(f'Invalid Steam API path at {installed}. Check the file or symbolic link.')
        stage.verify_macho(installed, arch)
        if not steam:
            return installed.resolve()
    if steam:
        stage.verify_macho(steam, arch)
        return steam
    return steam_api(cache)


def build(game, cache, jobs, steam, arch, *, server=False):
    cache.mkdir(parents=True, exist_ok=True)
    if server:
        if not (game / 'bms/gameinfo.txt').is_file() or not (game / 'bms/maps/dm_crossfire.bsp').is_file():
            raise ValueError(f'Expected a Black Mesa Dedicated Server installation at {game}.')
        options = ['--bms-dedicated']
    else:
        extract_resources.stage_retail(game_ui(game), cache / 'ui')
        if arch == 'arm64':     # the Metal renderer and its shader libraries are built for Apple silicon only
            subprocess.run(['xcrun', 'metal', '--version'], check=True)
        options = [f'--bms-ui-resources={cache / "ui"}']
    api = resolve_steam_api(game, cache, steam, arch)
    out = cache / ('server-build' if server else 'build')
    # Metal runs inside one Waf job. Keep its own compile and link pools serial.
    env = dict(os.environ, WAFLOCK='.lock-waf-bms-macos', PYTHONDONTWRITEBYTECODE='1',
               BMS_METAL_JOBS='1')
    subprocess.run([sys.executable, 'waf', 'configure', f'--bms-arch={arch}', f'--bms-brew-opt={BREW[arch]}',
                    f'--out={out}', *options, f'--bms-steam-api={api}'],
                   cwd=ROOT, env=env, check=True)
    subprocess.run([sys.executable, 'waf', 'build', f'-j{jobs}'], cwd=ROOT, env=env, check=True)
    with tempfile.TemporaryDirectory(dir=cache) as temp:
        runtime = Path(temp)
        stage.stage_runtime(out, runtime, BREW[arch] / 'qt@5', server=server, arch=arch)
        stage.install(runtime, game, runtime_only=True, server=server)
    script = 'srcds_mac.sh' if server else 'bms_mac.sh'
    print(f'Installed. Launch with Steam Play or run "{game}/{script}".')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path, nargs='?', help='Black Mesa folder (default: main Steam library)')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--notproton', action='store_true', help='register the Steam Play tool for both apps')
    mode.add_argument('--server', action='store_true', help='install the separate Black Mesa Dedicated Server')
    parser.add_argument('-j', type=int, default=2, help='parallel compile jobs')
    parser.add_argument('--steam-api', type=Path, help="use a local libsteam_api.dylib with this Mac's architecture")
    args = parser.parse_args()
    arch = platform.machine()
    translated = subprocess.run(['/usr/sbin/sysctl', '-n', 'sysctl.proc_translated'],
                                capture_output=True, text=True).stdout.strip() == '1'
    if sys.platform != 'darwin' or arch not in BREW or translated:
        parser.error('Use native Python on a Mac: arm64 Python on Apple silicon, x86_64 Python on an Intel Mac.')
    if args.notproton:
        if args.game or args.steam_api:
            parser.error('--notproton only registers the tool. Run again without it to install the game runtime.')
        subprocess.run([sys.executable, '-B', MAC / 'install/notproton_tool.py', 'install'], check=True)
        return
    if args.j < 1:
        parser.error('Provide at least one compile job.')
    folder = 'Black Mesa Dedicated Server' if args.server else 'Black Mesa'
    game = args.game or STEAM / 'steamapps/common' / folder
    try:
        build(game.expanduser().resolve(), CACHE, args.j, args.steam_api.resolve() if args.steam_api else None,
              arch, server=args.server)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        parser.exit(1, f'{exc}\n')


if __name__ == '__main__':
    main()
