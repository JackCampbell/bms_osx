#!/usr/bin/env python3
"""Integration 28: a copy of the staged game as stage.py left it, for test stages, while the user's own game runs
from int28/mac-game (which is only read here).

usage: pristine.py <int28-dir>
APFS-clones mac-game/game into pristine/game without what a game run creates (the Metal pipeline archive and
recipe list, saves, screenshots, logs). Files newer than evidence/tests-start.marker were written by a game
run: each is replaced by the retail depot's copy, or removed when the depot has none; steam_appid.txt gets
stage.py's content.
"""
import shutil
import subprocess
import sys
from pathlib import Path

root = Path(sys.argv[1]).resolve()
source, target = root / 'mac-game/game', root / 'pristine/game'
depot = Path('/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26768221')
marker = (root / 'evidence/tests-start.marker').stat().st_mtime
made_by_game = {'mtlpipelines', 'mtlpipelines.bin', 'save', 'screenshots', 'console.log'}
if target.exists():
    sys.exit('%s exists' % target)
target.mkdir(parents=True)
for entry in sorted(source.iterdir()):
    if entry.name == 'bms':
        (target / 'bms').mkdir()
        for child in sorted(entry.iterdir()):
            if child.name not in made_by_game:
                subprocess.run(['cp', '-c', '-R', '-P', str(child), str(target / 'bms' / child.name)], check=True)
    else:
        subprocess.run(['cp', '-c', '-R', '-P', str(entry), str(target / entry.name)], check=True)
changed = []
for path in sorted(target.rglob('*'), reverse=True):
    if path.is_symlink() or path.lstat().st_mtime <= marker:
        continue
    relative = path.relative_to(target)
    if path.is_dir():
        if not any(path.iterdir()) and not (depot / relative).is_dir():
            path.rmdir()
            changed.append('removed directory %s' % relative)
        continue
    if str(relative) == 'steam_appid.txt':
        path.write_text('362890\n')
        changed.append('reset %s' % relative)
    elif (depot / relative).is_file():
        path.unlink()
        shutil.copy2(depot / relative, path)
        path.chmod(path.stat().st_mode | 0o200)
        changed.append('from the depot: %s' % relative)
    else:
        path.unlink()
        changed.append('removed %s' % relative)
print('\n'.join(changed))
left = [str(p.relative_to(target)) for p in target.rglob('*')
        if not p.is_symlink() and p.is_file() and p.stat().st_mtime > marker and p.name != 'steam_appid.txt']
print('files still newer than the marker: %s' % (left or 'none'))
