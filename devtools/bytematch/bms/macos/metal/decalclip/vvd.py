#!/usr/bin/env python3
"""Lane bms-r13-decalclip: list a VVD's LOD0 vertices whose UV falls in a rectangle (u0 v0 u1 v1)."""
import struct, sys
d = open(sys.argv[1], 'rb').read()
ident, ver, cks, nlod = struct.unpack_from('<4siii', d, 0)
nverts = struct.unpack_from('<8i', d, 16)
nfix, fixoff, vertoff, tanoff = struct.unpack_from('<iiii', d, 48)
u0, v0, u1, v1 = map(float, sys.argv[2:6])
n = nverts[0]
print('verts', n, 'fixups', nfix)
for k in range(n):
    b = vertoff + k * 48
    w = struct.unpack_from('<3f', d, b)
    pos = struct.unpack_from('<3f', d, b + 16)
    nrm = struct.unpack_from('<3f', d, b + 28)
    uv = struct.unpack_from('<2f', d, b + 40)
    if u0 <= uv[0] <= u1 and v0 <= uv[1] <= v1:
        print(k, 'pos %.4f %.4f %.4f' % pos, 'n %.2f %.2f %.2f' % nrm, 'uv %.3f %.3f' % uv)
