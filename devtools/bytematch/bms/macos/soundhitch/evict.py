#!/usr/bin/env python3
"""Lane bms-r13-soundhitch: file-cache state of a stage's own sound files (resident | evict).

usage: evict.py resident|evict <stage>

Only the stage's regular files are touched: its APFS clones of the sound VPKs (stage.py) and its *.sound.cache
files. Never the depot files behind the other symlinks, which the user's own game shares. Uses
integration/int19/filecache.py (msync MS_INVALIDATE on read-only mappings; nothing is written).
"""
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'integration/int19'))
import filecache  # noqa: E402


def files(stage):
    for sub in ('bms', 'hl2'):
        for p in sorted((stage / sub).iterdir()):
            if p.is_symlink() or not p.is_file():
                continue
            if (p.suffix == '.vpk' and '_sound' in p.name) or p.name.endswith('.sound.cache'):
                yield p


def main():
    if len(sys.argv) != 3 or sys.argv[1] not in ('resident', 'evict'):
        sys.exit(__doc__)
    stage = Path(sys.argv[2]).resolve()
    total = res = 0
    def drop(path, address, size):
        if filecache.libc.msync(address, size, filecache.MS_INVALIDATE):
            raise OSError('msync', str(path))

    for p in files(stage):
        if sys.argv[1] == 'evict':
            _one(p, drop)
        total += p.stat().st_size
        res += _resident(p)
    print('%s: sound files %.0f MB, resident %.0f MB' % (sys.argv[1], total / 1e6, res / 1e6))


def _one(path, action):
    import mmap
    import os
    size = path.stat().st_size
    fd = os.open(path, os.O_RDONLY)
    try:
        address = filecache.libc.mmap(None, size, mmap.PROT_READ, mmap.MAP_SHARED, fd, 0)
        try:
            action(path, address, size)
        finally:
            filecache.libc.munmap(address, size)
    finally:
        os.close(fd)


def _resident(path):
    import ctypes
    out = [0]

    def count(p, address, size):
        pages = (size + filecache.PAGE - 1) // filecache.PAGE
        vector = ctypes.create_string_buffer(pages)
        if filecache.libc.mincore(address, size, vector):
            raise OSError('mincore', str(p))
        out[0] = min(size, sum(v & 1 for v in vector.raw[:pages]) * filecache.PAGE)

    _one(path, count)
    return out[0]


if __name__ == '__main__':
    main()
