#!/usr/bin/env python3
"""Install a staged macOS Black Mesa build into a Steam library folder, with a Black Mesa.app to launch it.

usage: install.py <staged game dir> [--dest DIR] [--steam-shortcut]

  <staged game dir>  a stage's game folder, such as intNN/mac-game/game
  --dest DIR         the install folder (default: /Volumes/Expansion/SteamLibrary/steamapps/common/Black Mesa)
  --steam-shortcut   add or update the "Black Mesa" non-Steam game in Steam's library; Steam must be quit first,
                     because Steam rewrites shortcuts.vdf when it exits

Black Mesa has no macOS depot, so Steam cannot launch the real Black Mesa entry on a Mac. Instead the build goes
into the library like a retail install (bms_osx, bin, bms, bshift, ... in DIR), and Steam launches it as a
non-Steam game through DIR/Black Mesa.app. The game still runs as app 362890 (steam_appid.txt), so Steam shows
it as Black Mesa and its saves and achievements work.

Updating keeps the player's data: the new build is cloned next to DIR, the saves and settings from DIR and the
stage are merged into it (copy_userdata.py, the newest file wins), then it replaces DIR. The build it replaced is
kept as "DIR.previous" for one rollback. Each launch writes its console output to
crash-analysis/play-MMDD-HHMM.log in the work folder (or ~/Library/Logs/Black Mesa when that folder is missing).
Nothing runs while a Black Mesa game is running.
"""
import argparse
import os
import plistlib
import shutil
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path

DEFAULT_DEST = Path('/Volumes/Expansion/SteamLibrary/steamapps/common/Black Mesa')
WORK = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
COPY_USERDATA = Path(__file__).resolve().parents[2] / 'integration/int33/copy_userdata.py'
STEAM = Path.home() / 'Library/Application Support/Steam'
APP_NAME = 'Black Mesa'
CARRY_DIRS = ('bms/custom', 'bshift/custom', 'bms/downloads')

LAUNCHER = r'''#!/bin/bash
# Black Mesa.app: runs the game in this install folder and keeps its console output.
GAME="$(cd "$(dirname "$0")/../../.." && pwd)"
LOGS="%(work)s/crash-analysis"
[ -d "$LOGS" ] || LOGS="$HOME/Library/Logs/Black Mesa"
mkdir -p "$LOGS"
exec "$GAME/bms.sh" -game bms "$@" > "$LOGS/play-$(date +%%m%%d-%%H%%M).log" 2>&1
'''


def game_running():
    out = subprocess.run(['ps', '-axo', 'pid=,command='], capture_output=True, text=True).stdout
    return [l.strip() for l in out.splitlines()
            if len(l.split()) > 1 and os.path.basename(l.split()[1]) in ('bms_osx', 'srcds_osx')
            and '-nobreakpad' not in l]


def steam_running():
    return subprocess.run(['pgrep', '-x', 'steam_osx'], capture_output=True).returncode == 0


def clone(src, dst):
    subprocess.run(['cp', '-c', '-R', str(src), str(dst)], check=True)


def write_launcher(dest):
    app = dest / (APP_NAME + '.app')
    if app.exists():
        shutil.rmtree(app)
    (app / 'Contents/MacOS').mkdir(parents=True)
    exe = app / 'Contents/MacOS/blackmesa'
    exe.write_text(LAUNCHER % {'work': WORK})
    exe.chmod(0o755)
    with open(app / 'Contents/Info.plist', 'wb') as f:
        plistlib.dump({'CFBundleName': APP_NAME, 'CFBundleDisplayName': APP_NAME,
                       'CFBundleIdentifier': 'org.sourceport.blackmesa.launcher',
                       'CFBundleExecutable': 'blackmesa', 'CFBundlePackageType': 'APPL',
                       'CFBundleShortVersionString': '1.0', 'LSMinimumSystemVersion': '11.0',
                       'LSArchitecturePriority': ['arm64']}, f)
    return app


def install(stage, dest):
    if not (stage / 'bms/gameinfo.txt').exists() or not (stage / 'bms_osx').exists():
        sys.exit('%s is not a staged game folder' % stage)
    new = dest.with_name(dest.name + '.new')
    previous = dest.with_name(dest.name + '.previous')
    if new.exists():
        shutil.rmtree(new)
    clone(stage, new)
    if dest.exists():
        subprocess.run([sys.executable, str(COPY_USERDATA), str(new), str(dest), str(stage)], check=True)
        for rel in CARRY_DIRS:
            if (dest / rel).is_dir() and not (new / rel).exists():
                clone(dest / rel, new / rel)
        if previous.exists():
            shutil.rmtree(previous)
        dest.rename(previous)
    new.rename(dest)
    return write_launcher(dest)


def vdf_read(data, i=0):
    """Binary VDF map starting at data[i]: returns (list of (key, value), next index)."""
    items = []
    while True:
        kind = data[i]
        i += 1
        if kind == 8:
            return items, i
        end = data.index(b'\0', i)
        key = data[i:end].decode('utf-8', 'surrogateescape')
        i = end + 1
        if kind == 0:
            value, i = vdf_read(data, i)
        elif kind == 1:
            end = data.index(b'\0', i)
            value = data[i:end].decode('utf-8', 'surrogateescape')
            i = end + 1
        elif kind == 2:
            value = struct.unpack_from('<I', data, i)[0]
            i += 4
        else:
            sys.exit('shortcuts.vdf: unknown field type %d' % kind)
        items.append((kind, key, value))


def vdf_write(items):
    out = b''
    for kind, key, value in items:
        out += bytes([kind]) + key.encode('utf-8', 'surrogateescape') + b'\0'
        if kind == 0:
            out += vdf_write(value)
        elif kind == 1:
            out += value.encode('utf-8', 'surrogateescape') + b'\0'
        else:
            out += struct.pack('<I', value)
    return out + b'\x08'


def steam_shortcut(dest, app):
    if steam_running():
        sys.exit('Steam is running: quit Steam (Steam > Quit Steam), then run this again with --steam-shortcut')
    exe = '"%s"' % app
    start = str(dest) + '/'
    appid = zlib.crc32((exe + APP_NAME).encode()) | 0x80000000
    entry = [(2, 'appid', appid), (1, 'AppName', APP_NAME), (1, 'Exe', exe), (1, 'StartDir', start),
             (1, 'icon', ''), (1, 'ShortcutPath', ''), (1, 'LaunchOptions', ''), (2, 'IsHidden', 0),
             (2, 'AllowDesktopConfig', 1), (2, 'AllowOverlay', 1), (2, 'OpenVR', 0), (2, 'Devkit', 0),
             (1, 'DevkitGameID', ''), (2, 'DevkitOverrideAppID', 0), (2, 'LastPlayTime', 0),
             (1, 'FlatpakAppID', ''), (0, 'tags', [])]
    users = [u for u in (STEAM / 'userdata').iterdir() if u.name.isdigit() and u.name != '0']
    if not users:
        sys.exit('no Steam user folder in %s' % (STEAM / 'userdata'))
    for user in users:
        path = user / 'config/shortcuts.vdf'
        if path.exists():
            data = path.read_bytes()
            root, _ = vdf_read(data, 0)
            shutil.copy2(path, path.with_name('shortcuts.vdf.bak-%s' % time.strftime('%Y%m%d-%H%M%S')))
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            root = [(0, 'shortcuts', [])]
        shortcuts = root[0][2]
        kept = [s for s in shortcuts if dict((k, v) for _, k, v in s[2]).get('AppName') != APP_NAME]
        old = [s for s in shortcuts if s not in kept]
        if old:  # keep play time and the user's launch options
            fields = dict((k, v) for _, k, v in old[0][2])
            entry = [(t, k, fields.get(k, v) if k in ('LastPlayTime', 'LaunchOptions') else v) for t, k, v in entry]
        kept.append((0, '', entry))
        root[0] = (0, 'shortcuts', [(0, str(n), s[2]) for n, s in enumerate(kept)])
        path.write_bytes(vdf_write(root))
        print('Steam shortcut "%s" written to %s' % (APP_NAME, path))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('stage', type=Path)
    parser.add_argument('--dest', type=Path, default=DEFAULT_DEST)
    parser.add_argument('--steam-shortcut', action='store_true')
    args = parser.parse_args()
    running = game_running()
    if running:
        sys.exit('Black Mesa is running, nothing installed:\n' + '\n'.join(running))
    app = install(args.stage.resolve(), args.dest)
    print('installed %s -> %s' % (args.stage, args.dest))
    print('launcher: %s' % app)
    if args.steam_shortcut:
        steam_shortcut(args.dest, app)


if __name__ == '__main__':
    main()
