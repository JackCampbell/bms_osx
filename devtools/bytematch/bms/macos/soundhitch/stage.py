#!/usr/bin/env python3
"""Lane bms-r13-soundhitch: a private test stage with sound (muted) and its own copies of the sound files.

usage: stage.py <name> [--engine <engine.dylib>] [--source <game dir>]

<lane>/stages/<name> is an APFS clone of --source (default int39/mac-game/game, only read), with:
- a private bundle identifier com.crowbarcollective.sh<7 hex> (same length; re-signed with the int23 test
  entitlements), so the stage never touches the game's Metal cache;
- no saves, screenshots or console.log of the user's; the lane's copies of the user's saves (<lane>/usersaves);
- ScreenWindowed 1;
- the sound VPKs (bms_sounds_misc_*, bms_sound_vo_english_*, hl2_sounds_misc_*) as APFS clones of the depot files
  instead of symlinks to them. The macOS file cache is per file, so evict.py can drop these clones from the cache
  ("cold disk") without evicting the depot files the user's own game reads;
- --engine: that engine.dylib (ad-hoc signed) instead of the staged one.
"""
import hashlib
import re
import shutil
import subprocess
import sys
from pathlib import Path

WORK = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
LANE = WORK / 'bms-r13-soundhitch'
HERE = Path(__file__).resolve().parent
ENTITLEMENTS = HERE.parents[1] / 'integration/int23/test-entitlements.plist'
GAME_ID = b'com.crowbarcollective.blackmesa'


def identifier(stage):
    ident = b'com.crowbarcollective.sh' + hashlib.sha1(str(stage.resolve()).encode()).hexdigest()[:7].encode()
    assert len(ident) == len(GAME_ID)
    return ident


def sound_files(stage):
    for sub in ('bms', 'hl2'):
        for p in sorted((stage / sub).iterdir()):
            if p.is_symlink() and p.suffix == '.vpk' and ('_sound' in p.name):
                yield p


def main():
    args = sys.argv[1:]
    opts = {'--engine': None, '--source': str(WORK / 'int39/mac-game/game')}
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
    subprocess.run(['cp', '-c', '-R', opts['--source'], str(stage)], check=True)
    bms = stage / 'bms'
    for junk in ('save', 'screenshots', 'console.log', 'demoheader.tmp'):
        p = bms / junk
        if p.is_dir() and not p.is_symlink():
            shutil.rmtree(p)
        elif p.exists() or p.is_symlink():
            p.unlink()
    (bms / 'save').mkdir()
    for f in (LANE / 'usersaves').iterdir():
        shutil.copy2(f, bms / 'save' / f.name)
    video = bms / 'cfg/videoconfig_mac.cfg'
    text = video.read_text(errors='surrogateescape')
    video.unlink()
    video.write_text(re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', text), errors='surrogateescape')
    for name in ('config.cfg', 'videoconfig_mac.cfg'):
        if 'cl_cloud_settings' in (bms / 'cfg' / name).read_text(errors='replace'):
            sys.exit('%s sets cl_cloud_settings' % name)
    n = 0
    for link in sound_files(stage):
        target = link.resolve()
        link.unlink()
        subprocess.run(['cp', '-c', str(target), str(link)], check=True)
        link.chmod(0o444)
        n += 1
    if opts['--engine']:
        dst = stage / 'bin/engine.dylib'
        dst.unlink()
        shutil.copyfile(opts['--engine'], dst)
        dst.chmod(0o755)
        subprocess.run(['codesign', '--force', '--sign', '-', str(dst)], check=True, capture_output=True)
    exe = stage / 'bms_osx'
    ident = identifier(stage)
    data = exe.read_bytes()
    exe.unlink()
    exe.write_bytes(data.replace(GAME_ID, ident))
    exe.chmod(0o755)
    data = exe.read_bytes()
    assert GAME_ID not in data and ident in data
    subprocess.run(['codesign', '--force', '--sign', '-', '--options', 'runtime', '--entitlements',
                    str(ENTITLEMENTS), str(exe)], check=True, capture_output=True)
    print('stage %s: bundle id %s, %d sound VPKs cloned%s' % (stage, ident.decode(), n,
          ', engine ' + opts['--engine'] if opts['--engine'] else ''))


if __name__ == '__main__':
    main()
