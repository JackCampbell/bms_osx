#!/usr/bin/env python3
"""How many of a list's MSAA recipes are a shipped recipe with only the sample count changed?
usage: variants.py <list with N-sample recipes> <shipped tometal_pipelines.bin> [tometal_maprecipes.bin]"""
import struct, sys, collections
SZ = 192
def recipes(path):
    d = open(path, 'rb').read()
    magic, ver, size = struct.unpack_from('<3I', d)
    assert magic == 0x504c544d and size == SZ
    return [d[12 + i * SZ:12 + (i + 1) * SZ] for i in range((len(d) - 12) // SZ)]
def maprecipes(path):
    d = open(path, 'rb').read()
    magic, ver, size = struct.unpack_from('<3I', d)
    assert magic == 0x4D50414D and size == SZ, hex(magic)
    out = []; o = 12
    # name (?), count, recipes: find format from loader: name is a NUL-terminated string? try both
    return d
SAMPLES = 176 + 5
def with_samples(r, n):
    b = bytearray(r); b[SAMPLES] = n; return bytes(b)
user = recipes(sys.argv[1])
shipped = set(recipes(sys.argv[2]))
print('shipped recipes', len(shipped), 'samples', collections.Counter(r[SAMPLES] for r in shipped))
hit = miss = 0
for r in user:
    if r[SAMPLES] <= 1:
        continue
    if with_samples(r, 1) in shipped:
        hit += 1
    else:
        miss += 1
print('user MSAA recipes: %d are a shipped 1x recipe with the sample count changed, %d are not' % (hit, miss))
# shipped recipes that look like backbuffer draws: one colour target BGRA8 (80/81), depth D32S8 (260)
def fmt(r):
    col = struct.unpack_from('<4I', r, 16); depth = struct.unpack_from('<I', r, 32)[0]
    return col, depth
bb = [r for r in shipped if fmt(r)[0][0] in (80, 81) and fmt(r)[0][1:] == (0, 0, 0)]
print('shipped recipes with one BGRA8 target:', len(bb), collections.Counter(fmt(r)[1] for r in bb))
