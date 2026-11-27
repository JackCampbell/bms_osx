#!/usr/bin/env python3
"""Drop the page cache of read-only files without root: mmap each and msync(MS_INVALIDATE).

usage: cache_evict.py <dir or file> ...
Nothing is written. Files are opened and mapped read-only.
"""
import ctypes
import mmap
import os
import sys
from pathlib import Path

libc = ctypes.CDLL(None, use_errno=True)
libc.mmap.restype = ctypes.c_void_p
libc.mmap.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_longlong]
libc.msync.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
libc.munmap.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
MS_INVALIDATE = 2

files = bytes_ = failed = 0
for arg in sys.argv[1:]:
    root = Path(arg)
    for path in ([root] if root.is_file() else sorted(p for p in root.rglob('*') if p.is_file())):
        size = path.stat().st_size
        if not size:
            continue
        fd = os.open(path, os.O_RDONLY)
        address = libc.mmap(None, size, mmap.PROT_READ, mmap.MAP_SHARED, fd, 0)
        if address == ctypes.c_void_p(-1).value or libc.msync(address, size, MS_INVALIDATE):
            failed += 1
        else:
            files += 1
            bytes_ += size
        if address != ctypes.c_void_p(-1).value:
            libc.munmap(address, size)
        os.close(fd)
print('evicted %d files, %.1f GB; %d failed' % (files, bytes_ / 1e9, failed))
