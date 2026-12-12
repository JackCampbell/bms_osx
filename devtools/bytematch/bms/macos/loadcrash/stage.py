#!/usr/bin/env python3
"""Lane bms-r13-loadcrash (from bms-r13-savehitch's stage.py): a private test stage with APFS clones of the user's saves.

usage: stage.py <name> [--fs <filesystem_stdio.dylib>] [--source <game dir>] [--links]

<lane>/stages/<name> is an APFS clone of --source (default int42/mac-game/game, only read), with:
- a private bundle identifier com.crowbarcollective.lc<7 hex> (same length; re-signed with the int23 test
  entitlements), so the stage never touches the game's Metal cache;
- no Metal-archive ".game-<pid>" markers of the user's running game, no saves, transition files, screenshots or console.log of the user's; copies of the user's saves from
  <lane>/the user's int42 saves;
- every VPK symlink under bms/, hl2/ and platform/ replaced by an APFS clone of the depot file. A clone shares the
  depot file's disk blocks (the same seeks) but is its own file in the macOS file cache, so evict.py can drop the
  stage's content ("cold disk") without touching the pages the user's own game reads;
  --links keeps the symlinks instead (warm runs while the user plays: they share the user's cached pages, read only);
- --fs: that filesystem_stdio.dylib (ad-hoc signed) instead of the staged one.
"""
import hashlib
import re
import shutil
import subprocess
import sys
from pathlib import Path

WORK = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
LANE = WORK / 'bms-r13-loadcrash'
USER_SAVES = WORK / 'int42/mac-game/game/bms/save'  # only read (APFS clones)
HERE = Path(__file__).resolve().parent
ENTITLEMENTS = HERE.parents[1] / 'integration/int23/test-entitlements.plist'
GAME_ID = b'com.crowbarcollective.blackmesa'


def identifier(stage):
    ident = b'com.crowbarcollective.lc' + hashlib.sha1(str(stage.resolve()).encode()).hexdigest()[:7].encode()
    assert len(ident) == len(GAME_ID)
    return ident


def content_links(stage):
    for sub in ('bms', 'hl2', 'platform'):
        d = stage / sub
        if d.is_dir():
            for p in sorted(d.iterdir()):
                if p.is_symlink() and p.suffix == '.vpk':
                    yield p


def main():
    args = sys.argv[1:]
    opts = {'--fs': None, '--source': str(WORK / 'int42/mac-game/game')}
    pos = []
    i = 0
    while i < len(args):
        if args[i] == '--links':
            i += 1
        elif args[i] in opts:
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
    # The Metal pipeline archive's ".game-<pid>" marker of the user's running game: cloned, it makes the stage treat
    # its archive as shared, so its pipelines are never kept and every launch compiles the menu's again.
    for marker in stage.rglob('.game-*'):
        marker.unlink()
    for f in sorted(USER_SAVES.iterdir()):
        if f.is_file() and not f.is_symlink():
            subprocess.run(['cp', '-c', '-p', str(f), str(bms / 'save' / f.name)], check=True)
    for name in ('config.cfg', 'videoconfig_mac.cfg'):
        p = bms / 'cfg' / name
        if p.exists() and 'cl_cloud_settings' in p.read_text(errors='replace'):
            sys.exit('%s sets cl_cloud_settings' % name)
    n = 0
    for link in ([] if '--links' in args else content_links(stage)):
        target = link.resolve()
        link.unlink()
        subprocess.run(['cp', '-c', str(target), str(link)], check=True)
        link.chmod(0o444)
        n += 1
    if opts['--fs']:
        dst = stage / 'bin/filesystem_stdio.dylib'
        dst.unlink()
        shutil.copyfile(opts['--fs'], dst)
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
    print('stage %s: bundle id %s, %d VPKs cloned%s' % (stage, ident.decode(), n,
          ', filesystem ' + opts['--fs'] if opts['--fs'] else ''))


if __name__ == '__main__':
    main()
