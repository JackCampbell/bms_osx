#!/usr/bin/env python3
"""Intel test kit: a private test stage from a local Black Mesa install plus the kit's x86_64 runtime.

usage: make_stage.py <Black Mesa folder (has bms/gameinfo.txt)> <new stage folder> [Blue Shift folder]

Content folders are real directories of symlinks, so the game's writes (cfg, saves, logs) stay in the stage and
the install is only read. Windows and Linux binaries are left out; the kit's runtime is copied over. Blue Shift (the
Workshop item's bshift folder, by default next to the install's steamapps/common) becomes the stage's bshift folder
when it is there.
"""
import re
import shutil
import subprocess
import sys
from pathlib import Path

BINARY = re.compile(r'\.(?:so|dll|dylib|exe|a|o|dbg)(?:\.|$)', re.I)
COPY = {'config.cfg', 'server.cfg', 'video.txt', 'videodefaults.txt', 'userconfig.cfg', 'gamestate.txt'}


def link(source, target):
    for entry in source.iterdir():
        dest = target / entry.name
        if entry.is_dir() and not entry.is_symlink():
            if entry.name in ('thirdparty', 'save', 'screenshots'):
                continue
            dest.mkdir(exist_ok=True)
            link(entry, dest)
        elif entry.is_file() and not BINARY.search(entry.name) and entry.suffix.lower() not in ('.log', '.sav'):
            if entry.name.lower() in COPY or entry.name.endswith('.cache'):
                shutil.copy2(entry, dest)
            else:
                dest.symlink_to(entry)


def main():
    content, stage = Path(sys.argv[1]).resolve(strict=True), Path(sys.argv[2]).resolve()
    if not (content / 'bms/gameinfo.txt').is_file():
        sys.exit(f'{content} has no bms/gameinfo.txt: not a Black Mesa install')
    if stage.exists():
        sys.exit(f'{stage} exists')
    stage.mkdir(parents=True)
    for name in ('bms', 'hl2', 'platform'):
        (stage / name).mkdir()
        link(content / name, stage / name)
    bshift = (Path(sys.argv[3]) if len(sys.argv) > 3 else
              content.parent.parent / 'workshop/content/362890/2424633574/bshift')
    if (bshift / 'gameinfo.txt').is_file():
        (stage / 'bshift').mkdir()
        link(bshift.resolve(), stage / 'bshift')
    (stage / 'bin').mkdir()
    for name in ('vidcfg.bin',):       # the only loose retail bin/ file the game reads
        if (content / 'bin' / name).is_file():
            (stage / 'bin' / name).symlink_to(content / 'bin' / name)
    runtime = Path(__file__).resolve().parent / 'game'
    subprocess.run(['cp', '-R', f'{runtime}/.', str(stage)], check=True)
    subprocess.run(['lipo', str(stage / 'bms_osx'), '-verify_arch', 'x86_64'], check=True)
    print(stage)


if __name__ == '__main__':
    main()
