#!/usr/bin/env python3
"""Install a staged macOS Black Mesa build over Steam's own Black Mesa install, the way HL2's `waf install` goes over
common/Half-Life 2: Steam owns the depot files, we add ours next to them, and Steam's Play runs bms_mac.sh.

usage: install.py <staged game dir> [--dest DIR] [--dry-run]

  <staged game dir>  a stage's game folder, such as intNN/mac-game/game
  --dest DIR         the Steam install folder (default: /Volumes/Expansion/SteamLibrary/steamapps/common/Black Mesa)
  --dry-run          print what would change, change nothing

Rules:
  - Depot files are never written: a stage entry whose path is in any depot manifest (362891, 362892, 362894,
    362895, any build in the depot store) is skipped, so Steam's updates and verifies leave our files alone and ours never
    replace Steam's. Stage files at a depot path with different content are listed (today only the stage's bms.sh,
    which bms_mac.sh replaces).
  - Our files (bms_osx, bin/*.dylib, Qt, ...) are cloned in; the list of what we installed is kept in
    DIR/.bms_mac_files, and files a newer stage no longer has are removed.
  - Saves and settings stay: copy_userdata.py merges the stage's into DIR, the newest file of each name winning.
  - bms_mac.sh (Steam's macOS launch entry, see appinfo.py) and play_blueshift.sh are written; steam_appid.txt is
    not installed, Steam passes the app ID.
  - When Steam has the Blue Shift Workshop item installed, the stage's bshift/ is not installed (the Add-ons menu would
    list Blue Shift twice); a bshift/ an older install left is removed, its saves and settings moved to the Workshop
    copy when that has none of the same name.
Steam must already have installed the game there (steam_real.py does the first install). Nothing runs while a Black
Mesa game is running.
"""
import argparse
import ctypes
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_DEST = Path('/Volumes/Expansion/SteamLibrary/steamapps/common/Black Mesa')
DEPOT_STORE = Path('/Volumes/Expansion/mac-ports/blackmesa-depot')
COPY_USERDATA = HERE.parents[1] / 'integration/int33/copy_userdata.py'
DEPOTS = ('362891', '362892', '362894', '362895')  # content, Linux, Windows, language
RECORD = '.bms_mac_files'
NOT_INSTALLED = {'steam_appid.txt', 'play_blueshift.sh', 'bms_mac.sh'}
USERDATA_FILES = {'cfg/config.cfg', 'cfg/videoconfig_mac.cfg', 'cfg/renderer_mac.cfg', 'glshaders.cfg',
                  'gamestate.txt'}
BSHIFT_WORKSHOP_ID = '2424633574'
PLAY_BLUESHIFT = '''#!/bin/bash
# Black Mesa: Blue Shift (Steam's Play starts Black Mesa; Blue Shift is also in its Add-ons menu).
exec "$(cd "${0%%/*}" && pwd)/bms_mac.sh" -game "%s" "$@"
'''


def workshop_bshift(dest):
    """Steam's installed copy of the Blue Shift Workshop item, or None."""
    folder = dest.parents[1] / 'workshop/content/362890' / BSHIFT_WORKSHOP_ID / 'bshift'
    return folder if (folder / 'gameinfo.txt').is_file() else None

_libc = ctypes.CDLL('libc.dylib', use_errno=True)


def clone(src, dst):
    """APFS clone of a file (a copy when the volumes differ), replacing dst."""
    tmp = dst.with_name(dst.name + '.bms-install')
    if os.path.lexists(tmp):
        tmp.unlink()
    if _libc.clonefile(os.fsencode(src), os.fsencode(tmp), 0) != 0:
        shutil.copy2(src, tmp)
    os.replace(tmp, dst)


def game_running():
    """The player's Black Mesa games (test games run with -nobreakpad and do not count)."""
    running = []
    out = subprocess.run(['ps', '-axo', 'pid=,comm='], capture_output=True, text=True).stdout
    for pid, _, exe in (line.strip().partition(' ') for line in out.splitlines()):
        if os.path.basename(exe.strip()) in ('bms_osx', 'srcds_osx'):
            command = subprocess.run(['ps', '-o', 'command=', '-p', pid], capture_output=True, text=True).stdout
            if '-nobreakpad' not in command:
                running.append('%s %s' % (pid, command.strip()))
    return running


def store_manifests():
    """(depot, gid, manifest, build folder) for every Black Mesa depot manifest in the depot store."""
    for manifest in sorted(DEPOT_STORE.glob('depots/*/*/.DepotDownloader/*.manifest')):
        depot, _, gid = manifest.stem.partition('_')
        if depot in DEPOTS:
            yield depot, gid, manifest, manifest.parent.parent


def depot_paths():
    """{relative path: set of SHA-1s} over every depot manifest in the store."""
    from steamfiles import manifest_files
    paths, seen = {}, set()
    for depot, gid, manifest, _ in store_manifests():
        if (depot, gid) in seen:
            continue
        seen.add((depot, gid))
        for rel, (_, sha) in manifest_files(manifest).items():
            paths.setdefault(rel, set()).add(sha)
    return paths


def is_userdata(rel):
    mod, _, rest = rel.partition('/')
    return mod in ('bms', 'bshift') and (rest.startswith('save/') or rest in USERDATA_FILES)


def stage_entries(stage):
    """Files and symlinks (symlinked folders included, not followed) of a stage, relative paths."""
    for folder, dirs, files in os.walk(stage):
        for name in list(dirs):
            if os.path.islink(os.path.join(folder, name)):
                dirs.remove(name)
                files.append(name)
        for name in files:
            yield os.path.relpath(os.path.join(folder, name), stage)


def plan(stage, dest):
    from steamfiles import sha1_file
    def keep_local(rel):
        return (rel in NOT_INSTALLED or is_userdata(rel) or
                rel == 'bin/offline' or rel.startswith('bin/offline/') or
                (rel == 'bin/libsteam_api.dylib' and os.path.lexists(dest / rel)))

    from_workshop = workshop_bshift(dest) is not None
    depot = depot_paths()
    store = os.path.realpath(DEPOT_STORE) + '/'
    ours, depot_named, differs = {}, 0, []
    for rel in stage_entries(stage):
        src = stage / rel
        if keep_local(rel) or (from_workshop and rel.startswith('bshift/')):
            continue
        if os.path.islink(src) and os.path.realpath(src).startswith(store):
            depot_named += 1
            continue
        if rel in depot:
            depot_named += 1
            if not os.path.islink(src) and sha1_file(src) not in depot[rel]:
                differs.append(rel)
            continue
        ours[rel] = src
    record = dest / RECORD
    old = set(record.read_text().splitlines()) if record.exists() else set()
    stale = sorted(r for r in old - set(ours) if r not in depot and not keep_local(r) and os.path.lexists(dest / r))
    changed = [r for r in ours if not same(ours[r], dest / r)]
    return ours, changed, stale, depot_named, differs


def same(src, dst):
    if os.path.islink(src):
        return os.path.islink(dst) and os.readlink(src) == os.readlink(dst)
    if os.path.islink(dst) or not dst.is_file():
        return False
    a, b = src.stat(), dst.stat()
    return a.st_size == b.st_size and int(a.st_mtime) == int(b.st_mtime)


def install(stage, dest, dry_run=False):
    if not (stage / 'bms/gameinfo.txt').exists() or not (stage / 'bms_osx').exists():
        sys.exit('%s is not a staged game folder' % stage)
    if not (dest / 'bms/gameinfo.txt').exists():
        sys.exit('%s is not a Black Mesa install: let Steam install it first (steam_real.py)' % dest)
    ours, changed, stale, depot_named, differs = plan(stage, dest)
    print('%s -> %s' % (stage, dest))
    print('  our files: %d, %d new or changed; %d stale to remove; %d depot paths left to Steam'
          % (len(ours), len(changed), len(stale), depot_named))
    for rel in differs:
        print('  not installed, a depot file with other content: %s' % rel)
    if dry_run:
        for rel in stale:
            print('  would remove %s' % rel)
        return
    for rel in changed:
        src, dst = ours[rel], dest / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if os.path.isdir(dst) and not os.path.islink(dst):
            shutil.rmtree(dst)
        if os.path.islink(src):
            if os.path.lexists(dst):
                dst.unlink()
            os.symlink(os.readlink(src), dst)
        else:
            clone(src, dst)
    for rel in stale:
        (dest / rel).unlink()
    workshop = workshop_bshift(dest)
    if workshop and (dest / 'bshift').is_dir() and not os.path.lexists(dest / 'bshift/gameinfo.txt'):
        move_to_workshop(dest / 'bshift', workshop)
    bshift = workshop or (dest / 'bshift' if (dest / 'bshift/gameinfo.txt').exists() else None)
    for name, text in (('bms_mac.sh', (HERE / 'bms_mac.sh').read_text()),
                       ('play_blueshift.sh', PLAY_BLUESHIFT % (bshift or ''))):
        if name == 'play_blueshift.sh' and not bshift:
            if os.path.lexists(dest / name):
                (dest / name).unlink()
            continue
        (dest / name).write_text(text)
        (dest / name).chmod(0o755)
    (dest / RECORD).write_text(''.join(r + '\n' for r in sorted(ours)))
    subprocess.run([sys.executable, str(COPY_USERDATA), str(dest), str(stage)], check=True)


def move_to_workshop(local, workshop):
    """The saves and settings a removed bshift/ install left: into the Workshop copy, unless it has a file of that name;
    then the folder goes when nothing else is left in it."""
    for path in sorted(local.rglob('*')):
        rel = 'bshift/' + str(path.relative_to(local))
        if path.is_file() and not path.is_symlink() and is_userdata(rel):
            target = workshop / path.relative_to(local)
            if target.exists():
                print('  kept %s: the Workshop copy has its own' % rel)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.move(str(path), str(target))
            print('  moved %s to the Workshop copy' % rel)
    for folder in sorted((p for p in local.rglob('*') if p.is_dir() and not p.is_symlink()), reverse=True):
        if not any(folder.iterdir()):
            folder.rmdir()
    if not any(local.iterdir()):
        local.rmdir()
    else:
        print('  %s still has files we did not install, left as it is' % local)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('stage', type=Path)
    parser.add_argument('--dest', type=Path, default=DEFAULT_DEST)
    parser.add_argument('--dry-run', action='store_true')
    args = parser.parse_args()
    running = game_running()
    if running:
        sys.exit('Black Mesa is running, nothing installed:\n' + '\n'.join(running))
    install(args.stage.resolve(), args.dest, args.dry_run)


sys.path.insert(0, str(HERE))
if __name__ == '__main__':
    main()
