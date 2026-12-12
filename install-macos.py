#!/usr/bin/env python3
"""Build the Apple Silicon runtime and install it alongside a Steam copy of Black Mesa."""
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


def build(game, cache, jobs, steam):
    ui = game_ui(game)
    cache.mkdir(parents=True, exist_ok=True)
    extract_resources.stage_retail(ui, cache / 'ui')
    api = steam or steam_api(cache)
    out = cache / 'build'
    # Metal runs inside one Waf job. Keep its own compile and link pools serial.
    env = dict(os.environ, WAFLOCK='.lock-waf-bms-macos', PYTHONDONTWRITEBYTECODE='1',
               BMS_METAL_JOBS='1')
    subprocess.run(['xcrun', 'metal', '--version'], check=True)
    subprocess.run([sys.executable, 'waf', 'configure', '--bms-arch=arm64', f'--out={out}',
                    f'--bms-ui-resources={cache / "ui"}', f'--bms-steam-api={api}'],
                   cwd=ROOT, env=env, check=True)
    subprocess.run([sys.executable, 'waf', 'build', f'-j{jobs}'], cwd=ROOT, env=env, check=True)
    with tempfile.TemporaryDirectory(dir=cache) as temp:
        runtime = Path(temp)
        stage.stage_runtime(out, runtime, Path('/opt/homebrew/opt/qt@5'))
        stage.install(runtime, game, runtime_only=True)
    print(f'Installed. Launch with Steam Play or run "{game}/bms_mac.sh" (add --offline for local play).')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path, nargs='?', help='Black Mesa folder (default: main Steam library)')
    parser.add_argument('--notproton', action='store_true', help='only register the Steam Play tool, then exit')
    parser.add_argument('-j', type=int, default=2, help='parallel compile jobs')
    parser.add_argument('--steam-api', type=Path, help='use a local arm64 libsteam_api.dylib')
    args = parser.parse_args()
    if sys.platform != 'darwin' or platform.machine() != 'arm64':
        parser.error('Use native arm64 Python on an Apple Silicon Mac.')
    if args.notproton:
        if args.game or args.steam_api:
            parser.error('--notproton only registers the tool. Run again without it to install the game runtime.')
        subprocess.run([sys.executable, '-B', MAC / 'install/notproton_tool.py', 'install'], check=True)
        return
    if args.j < 1:
        parser.error('Provide at least one compile job.')
    game = args.game or STEAM / 'steamapps/common/Black Mesa'
    try:
        build(game.expanduser().resolve(), CACHE, args.j, args.steam_api.resolve() if args.steam_api else None)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        parser.exit(1, f'{exc}\n')


if __name__ == '__main__':
    main()
