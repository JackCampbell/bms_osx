#!/usr/bin/env python3
"""Decode a tometal mtlpipelines.bin (MtlPipelineRecipe, 192 bytes): count by samples / colour formats / depth."""
import struct, sys, collections
d = open(sys.argv[1], 'rb').read()
magic, ver, size = struct.unpack_from('<3I', d)
assert magic == 0x504c544d and size == 192, (hex(magic), size)
n = (len(d) - 12) // size
c = collections.Counter()
for i in range(n):
    o = 12 + i * size
    vs, ps = struct.unpack_from('<2Q', d, o)
    col = struct.unpack_from('<4I', d, o + 16)
    depth, sten = struct.unpack_from('<2I', d, o + 32)
    tail = d[o + 176:o + 192]
    wm = tail[0:4]; alphaTest, samples, a2c, blend = tail[4:8]
    c[(samples, col[0], col[1], col[2], depth, blend, alphaTest)] += 1
print(n, 'recipes')
print('samples,col0,col1,col2,depth,blend,alphatest: count')
for k, v in sorted(c.items(), key=lambda x: -x[1]):
    print(k, v)
