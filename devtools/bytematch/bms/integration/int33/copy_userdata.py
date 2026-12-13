#!/usr/bin/env python3
"""Copy the user's saves, settings and shader list into integration 33's game folder (sources are only read).

usage: copy_userdata.py <destination game> <source game> [<source game> ...]
As integrations 26 to 28 did, for bms and bshift: saves are the union of the sources' save/ folders, the newest
file of each name winning; cfg/config.cfg and cfg/videoconfig_mac.cfg both come from the source whose
settings are newer (the first source on a tie). bms/glshaders.cfg, cfg/renderer_mac.cfg and
gamestate.txt, when a source has one, are copied as they are, from the source with the newest. Times are kept and every copy
is checked. A destination file newer than what would replace it is kept as it is and reported. The run stops while
the player's own game, or one from any of these folders, is running.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

CFGS = ('cfg/config.cfg', 'cfg/videoconfig_mac.cfg')
WHOLE = {'bms': ('glshaders.cfg', 'cfg/renderer_mac.cfg', 'gamestate.txt'),
         'bshift': ('glshaders.cfg', 'gamestate.txt')}


def digest(path):
    h = hashlib.sha256()
    with open(path, 'rb') as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()[:16]


def stamp(path):
    return time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(path.stat().st_mtime))


def mtime(path):
    return path.stat().st_mtime if path.is_file() and not path.is_symlink() else 0


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    destination = Path(sys.argv[1]).resolve()
    sources = [Path(a).resolve() for a in sys.argv[2:]]
    if destination in sources or not (destination / 'bms/gameinfo.txt').exists():
        sys.exit(__doc__)
    # The player's own game (any without -nobreakpad: test games run through launch.sh, which adds it) or one from
    # any of these folders: wait until it quits, its files change while it runs.
    # Processes whose executable is the game (a shell or a tool that only names it does not count).
    running = []
    for line in subprocess.run(['ps', '-axo', 'pid=,comm='], capture_output=True, text=True).stdout.splitlines():
        pid, _, executable = line.strip().partition(' ')
        if os.path.basename(executable.strip()) not in ('bms_osx', 'srcds_osx'):
            continue
        command = subprocess.run(['ps', '-o', 'command=', '-p', pid], capture_output=True, text=True).stdout.strip()
        if '-nobreakpad' not in command or any(str(folder) + '/' in command for folder in [destination, *sources]):
            running.append('%s %s' % (pid, command))
    if running:
        sys.exit('a game is running, nothing copied:\n%s' % '\n'.join(running))
    wrong = 0
    for mod in ('bms', 'bshift'):
        roots = [s / mod for s in sources if (s / mod).is_dir()]
        # a stage without Blue Shift (no bshift_setup.py), or a destination without it (Steam's Workshop copy is used)
        if not roots or not (destination / mod / 'gameinfo.txt').exists():
            continue
        chosen, differ = {}, []
        for name in sorted({'save/' + f.name for s in roots for f in (s / 'save').glob('*') if f.is_file()}):
            present = [s for s in roots if mtime(s / name)]
            chosen[name] = max(present, key=lambda s: mtime(s / name))
            if len({digest(s / name) for s in present}) > 1:
                differ.append(name)
        newer = max(roots, key=lambda s: max(mtime(s / n) for n in CFGS))
        for name in CFGS:
            if mtime(newer / name):
                chosen[name] = newer
        for name in WHOLE[mod]:
            present = [s for s in roots if mtime(s / name)]
            if present:
                chosen[name] = max(present, key=lambda s: mtime(s / name))
        kept = 0
        for name, source in sorted(chosen.items()):
            origin, target = source / name, destination / mod / name
            target.parent.mkdir(exist_ok=True)
            if target.is_symlink():
                sys.exit('%s is a link' % target)
            if int(mtime(target)) > int(mtime(origin)):
                kept += 1
                print('KEPT the newer destination file (%s)  %s  %s/%s' % (
                    'same content' if digest(target) == digest(origin) else 'DIFFERS from the source',
                    stamp(target), mod, name))
                continue
            shutil.copy2(origin, target)
            same = digest(target) == digest(origin) and int(mtime(target)) == int(mtime(origin))
            wrong += not same
            print('%s  %s  %8d  %s/%s  <- %s%s' % (
                digest(target), stamp(target), target.stat().st_size, mod, name,
                str(source).split('/blackmesa-work/')[-1], '' if same else '  MISMATCH'))
        print('%s: %d files copied (%d saves), %d newer destination files kept; save files that differ between sources: '
              '%s; settings from %s' % (
            mod, len(chosen) - kept, sum(n.startswith('save/') for n in chosen), kept, ', '.join(differ) or 'none',
            newer if any(mtime(newer / n) for n in CFGS) else 'nowhere'))
    print('%d checksum or time mismatches' % wrong)
    sys.exit(1 if wrong else 0)


if __name__ == '__main__':
    main()
