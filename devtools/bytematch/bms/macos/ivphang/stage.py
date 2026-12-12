#!/usr/bin/env python3
"""Lane bms-r14-ivphang: a private test stage with the bm_c4a1b1 hang saves.

usage: stage.py <name> [--source <game dir>] [--vphysics <vphysics.dylib>]

<lane>/stages/<name> is an APFS clone of --source (default int45/mac-game/game, only read) with a private bundle
identifier com.crowbarcollective.ih<7 hex> (same length, re-signed with the int23 test entitlements, get-task-allow
for sample/lldb attach), none of the user's saves, console.log or Metal-archive markers, and APFS clones of the
repro saves. VPKs stay symlinks into the read-only depot. --vphysics swaps in that vphysics.dylib (ad hoc signed).
"""
import hashlib
import shutil
import subprocess
import sys
from pathlib import Path

WORK = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
LANE = WORK / 'bms-r14-ivphang'
SAVES = WORK / 'repro/ivp-hang-1211/save'
ENTITLEMENTS = Path(__file__).resolve().parents[2] / 'integration/int23/test-entitlements.plist'
GAME_ID = b'com.crowbarcollective.blackmesa'


def main():
    args = sys.argv[1:]
    opts = {'--source': str(WORK / 'int45/mac-game/game'), '--vphysics': None}
    pos = []
    i = 0
    while i < len(args):
        if args[i] in opts:
            opts[args[i]] = args[i + 1]
            i += 2
        else:
            pos.append(args[i])
            i += 1
    if len(pos) != 1:
        sys.exit(__doc__)
    stage = LANE / 'stages' / pos[0]
    if stage.exists():
        sys.exit('%s exists' % stage)
    stage.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(['cp', '-c', '-R', opts['--source'], str(stage)], check=True)
    bms = stage / 'bms'
    for junk in ('save', 'screenshots', 'console.log', 'demoheader.tmp'):
        p = bms / junk
        if p.is_dir() and not p.is_symlink():
            shutil.rmtree(p)
        elif p.exists() or p.is_symlink():
            p.unlink()
    (bms / 'save').mkdir()
    for marker in stage.rglob('.game-*'):
        marker.unlink()
    for f in sorted(SAVES.iterdir()):
        subprocess.run(['cp', '-c', '-p', str(f), str(bms / 'save' / f.name)], check=True)
    for name in ('config.cfg', 'videoconfig_mac.cfg'):
        p = bms / 'cfg' / name
        if p.exists() and 'cl_cloud_settings' in p.read_text(errors='replace'):
            sys.exit('%s sets cl_cloud_settings' % name)
    if opts['--vphysics']:
        dst = stage / 'bin/vphysics.dylib'
        dst.unlink()
        shutil.copyfile(opts['--vphysics'], dst)
        dst.chmod(0o755)
        subprocess.run(['codesign', '--force', '--sign', '-', str(dst)], check=True, capture_output=True)
    exe = stage / 'bms_osx'
    ident = b'com.crowbarcollective.ih' + hashlib.sha1(str(stage.resolve()).encode()).hexdigest()[:7].encode()
    assert len(ident) == len(GAME_ID)
    data = exe.read_bytes()
    exe.unlink()
    exe.write_bytes(data.replace(GAME_ID, ident))
    exe.chmod(0o755)
    data = exe.read_bytes()
    assert GAME_ID not in data and ident in data
    subprocess.run(['codesign', '--force', '--sign', '-', '--options', 'runtime', '--entitlements',
                    str(ENTITLEMENTS), str(exe)], check=True, capture_output=True)
    print('stage %s: bundle id %s%s' % (stage, ident.decode(), ', vphysics ' + opts['--vphysics'] if opts['--vphysics'] else ''))


if __name__ == '__main__':
    main()
