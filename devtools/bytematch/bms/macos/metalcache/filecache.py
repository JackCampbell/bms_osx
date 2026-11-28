#!/usr/bin/env python3
"""How much of the game content is in the macOS file cache, and dropping it (integration 20).

usage: filecache.py resident|evict [dir]
`resident` counts the resident pages (mincore) of every regular file under dir. `evict` asks the
kernel to drop them (msync MS_INVALIDATE on a read-only shared mapping, as vmtouch does on macOS),
which needs no privileges and never writes the files. The default dir is the retail content depot
that the game stages link to.
"""
import ctypes
import ctypes.util
import json
import mmap
import os
import sys
import time
from pathlib import Path

CONTENT = Path('/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26768221')
PAGE = mmap.PAGESIZE
MS_INVALIDATE = 0x0002

libc = ctypes.CDLL(ctypes.util.find_library('c'), use_errno=True)
libc.mmap.restype = ctypes.c_void_p
libc.mmap.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_longlong]
libc.munmap.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
libc.msync.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
libc.mincore.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_char_p]


def walk(root):
    for directory, _, names in os.walk(root):
        for name in names:
            path = Path(directory) / name
            if path.is_file() and not path.is_symlink() and path.stat().st_size:
                yield path


def each_mapping(root, action):
    for path in walk(root):
        size = path.stat().st_size
        fd = os.open(path, os.O_RDONLY)
        try:
            address = libc.mmap(None, size, mmap.PROT_READ, mmap.MAP_SHARED, fd, 0)
            if address is None or address == ctypes.c_void_p(-1).value:
                raise OSError(ctypes.get_errno(), 'mmap', str(path))
            try:
                action(path, address, size)
            finally:
                libc.munmap(address, size)
        finally:
            os.close(fd)


def resident(root=CONTENT, per_file=None):
    """Totals; per_file, if given, is filled with each file's resident bytes."""
    totals = dict(files=0, bytes=0, resident_bytes=0)

    def count(path, address, size):
        pages = (size + PAGE - 1) // PAGE
        vector = ctypes.create_string_buffer(pages)
        if libc.mincore(address, size, vector):
            raise OSError(ctypes.get_errno(), 'mincore', str(path))
        inside = sum(v & 1 for v in vector.raw[:pages])
        totals['files'] += 1
        totals['bytes'] += size
        totals['resident_bytes'] += min(size, inside * PAGE)
        if per_file is not None:
            per_file[str(path.relative_to(root))] = min(size, inside * PAGE)

    each_mapping(root, count)
    return totals


def evict(root=CONTENT):
    def drop(path, address, size):
        if libc.msync(address, size, MS_INVALIDATE):
            raise OSError(ctypes.get_errno(), 'msync', str(path))

    each_mapping(root, drop)


if __name__ == '__main__':
    if len(sys.argv) < 2 or sys.argv[1] not in ('resident', 'evict'):
        sys.exit(__doc__)
    target = Path(sys.argv[2]) if len(sys.argv) > 2 else CONTENT
    started = time.time()
    if sys.argv[1] == 'evict':
        before = resident(target)
        evict(target)
        print(json.dumps(dict(before=before, after=resident(target), seconds=round(time.time() - started, 1))))
    else:
        print(json.dumps(dict(resident(target), seconds=round(time.time() - started, 1))))
