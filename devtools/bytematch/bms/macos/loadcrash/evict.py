#!/usr/bin/env python3
"""Lane bms-r13-loadcrash (copy of bms-r13-savehitch's evict.py): file-cache state of a stage's own content clones (resident | evict).

usage: evict.py resident|evict <stage>

Only the stage's regular .vpk files under bms/, hl2/ and platform/ (its APFS clones, stage.py) and its bms/save/*.sav
files are touched; never a
symlink or what it points to (the depot files the user's own game shares). msync MS_INVALIDATE on read-only
mappings, as integration/int19/filecache.py does; nothing is written.
"""
import ctypes
import ctypes.util
import mmap
import os
import sys
from pathlib import Path

PAGE = mmap.PAGESIZE
MS_INVALIDATE = 0x0002
libc = ctypes.CDLL(ctypes.util.find_library('c'), use_errno=True)
libc.mmap.restype = ctypes.c_void_p
libc.mmap.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_longlong]
libc.munmap.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
libc.msync.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
libc.mincore.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_char_p]


def files(stage):
    for sub in ('bms', 'hl2', 'platform'):
        d = stage / sub
        if not d.is_dir():
            continue
        for p in sorted(d.iterdir()):
            if p.suffix == '.vpk' and not p.is_symlink() and p.is_file():
                yield p
    # the stage's saves (stage.py copies, or APFS clones of the user's): the menu's save list reads them
    d = stage / 'bms' / 'save'
    if d.is_dir():
        for p in sorted(d.iterdir()):
            if p.suffix in ('.sav', '.tga') and not p.is_symlink() and p.is_file():
                yield p


def mapped(path, action):
    size = path.stat().st_size
    if not size:
        return 0
    fd = os.open(path, os.O_RDONLY)
    try:
        address = libc.mmap(None, size, mmap.PROT_READ, mmap.MAP_SHARED, fd, 0)
        if address is None or address == ctypes.c_void_p(-1).value:
            raise OSError(ctypes.get_errno(), 'mmap', str(path))
        try:
            return action(address, size)
        finally:
            libc.munmap(address, size)
    finally:
        os.close(fd)


def resident_bytes(address, size):
    pages = (size + PAGE - 1) // PAGE
    vec = ctypes.create_string_buffer(pages)
    if libc.mincore(address, size, vec):
        raise OSError(ctypes.get_errno(), 'mincore')
    return sum(1 for b in vec.raw if b & 1) * PAGE


def drop(address, size):
    if libc.msync(address, size, MS_INVALIDATE):
        raise OSError(ctypes.get_errno(), 'msync')
    return 0


def main():
    if len(sys.argv) != 3 or sys.argv[1] not in ('resident', 'evict'):
        sys.exit(__doc__)
    stage = Path(sys.argv[2]).resolve()
    assert '/bms-r13-loadcrash/stages/' in str(stage), stage
    total = res = n = 0
    for p in files(stage):
        if sys.argv[1] == 'evict':
            mapped(p, drop)
        total += p.stat().st_size
        res += mapped(p, resident_bytes)
        n += 1
    print('%s: %d content clones %.1f GB, resident %.0f MB' % (sys.argv[1], n, total / 1e9, res / 1e6))


if __name__ == '__main__':
    main()
