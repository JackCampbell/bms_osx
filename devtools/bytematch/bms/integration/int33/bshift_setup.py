#!/usr/bin/env python3
"""Integration 33: Black Mesa: Blue Shift in the staged game folder, as integration 28 set it up.

usage: bshift_setup.py <game folder>
<game>/bshift gets the Workshop content's file list from lane bms-r12-blueshift: the VPKs as links to it (keep that
folder), every other file as a writable copy with its time kept. play_blueshift.sh (next to this script) goes into
the game folder. Refuses when <game>/bshift exists. The content is only read.
"""
import shutil
import stat
import sys
from pathlib import Path

CONTENT = Path('/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-blueshift/content/steamapps/workshop/content/'
               '362890/2424633574/bshift')


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    game = Path(sys.argv[1]).resolve()
    if not (game / 'bms/gameinfo.txt').exists() or (game / 'bshift').exists():
        sys.exit('%s: no bms/gameinfo.txt, or bshift already exists' % game)
    links = copies = 0
    for source in sorted(CONTENT.rglob('*')):
        target = game / 'bshift' / source.relative_to(CONTENT)
        if source.is_dir():
            target.mkdir(parents=True, exist_ok=True)
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        if source.suffix.lower() == '.vpk':
            target.symlink_to(source)
            links += 1
        else:
            shutil.copy2(source, target)
            target.chmod(target.stat().st_mode | stat.S_IWUSR)
            copies += 1
    script = game / 'play_blueshift.sh'
    shutil.copyfile(Path(__file__).with_name('play_blueshift.sh'), script)
    script.chmod(0o755)
    print('%s: %d VPK links, %d copied files; %s' % (game / 'bshift', links, copies, script))


if __name__ == '__main__':
    main()
