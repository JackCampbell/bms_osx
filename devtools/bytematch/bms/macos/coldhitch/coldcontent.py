#!/usr/bin/env python3
"""Cold or warm game content for one test stage, without sudo (lane bms-r12-coldhitch).

usage: coldcontent.py clone <stage> <dir>     point the stage's content links at fresh APFS clones in <dir>
       coldcontent.py restore <stage> <dir>   point them back at the originals and delete <dir>
       coldcontent.py resident <dir>          bytes of <dir> in the file cache (mincore)

A stage links its VPKs (bms/, hl2/, platform/, bshift/) to the read-only retail depot. `purge` needs root, and evicting
the depot's own pages (filecache.py evict) would also make the user's game, which reads the same files, start cold.
macOS caches file pages per vnode, so an APFS clone (clonefile) is a new file whose pages are not cached: the
first read of each page comes from the USB disk, as on a fresh boot, while the original files, their cache and every
other stage are left alone. Clones share the data blocks, so they cost no disk space; deleting them only frees
metadata. A second run with the same clones is the warm case.
"""
import ctypes
import ctypes.util
import json
import os
import shutil
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent.parent / "integration" / "int19"))
import filecache  # noqa: E402

GAMEDIRS = ("bms", "hl2", "platform", "bshift")
libc = ctypes.CDLL(ctypes.util.find_library("c"), use_errno=True)
libc.clonefile.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32]


def links(stage):
    for top in GAMEDIRS:
        root = stage / top
        if not root.exists():
            continue
        for directory, dirs, names in os.walk(root):
            for name in names + dirs:
                path = Path(directory) / name
                if path.is_symlink():
                    target = Path(os.readlink(path))
                    if target.is_absolute() and target.is_file():
                        yield path, target


def clone(stage, out):
    out.mkdir(parents=True, exist_ok=False)
    table, started, total = {}, time.time(), 0
    for i, (link, target) in enumerate(links(stage)):
        copy = out / f"{i:04d}_{target.name}"
        if libc.clonefile(str(target).encode(), str(copy).encode(), 0):
            raise OSError(ctypes.get_errno(), "clonefile", str(target))
        table[str(link)] = str(target)
        total += copy.stat().st_size
        tmp = link.with_name(link.name + ".coldtmp")
        os.symlink(copy, tmp)
        os.replace(tmp, link)
    (out / "links.json").write_text(json.dumps(table, indent=0))
    print(json.dumps(dict(links=len(table), bytes=total, seconds=round(time.time() - started, 1),
                          resident=filecache.resident(out))))


def restore(stage, out):
    table = json.loads((out / "links.json").read_text())
    for link, target in table.items():
        link = Path(link)
        assert link.is_relative_to(stage), link
        tmp = link.with_name(link.name + ".coldtmp")
        os.symlink(target, tmp)
        os.replace(tmp, link)
    shutil.rmtree(out)
    print(json.dumps(dict(restored=len(table))))


if __name__ == "__main__":
    if len(sys.argv) < 3 or sys.argv[1] not in ("clone", "restore", "resident"):
        sys.exit(__doc__)
    if sys.argv[1] == "resident":
        print(json.dumps(filecache.resident(Path(sys.argv[2]))))
    else:
        (clone if sys.argv[1] == "clone" else restore)(Path(sys.argv[2]).resolve(), Path(sys.argv[3]).resolve())
