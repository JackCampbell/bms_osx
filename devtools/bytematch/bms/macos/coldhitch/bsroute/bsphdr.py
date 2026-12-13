#!/usr/bin/env python3
"""bsphdr.py <dir.vpk> <path in vpk>: the BSP's lump table (offset, length, version, fourCC) read from the VPK."""
import struct, sys, os
dirp, want = sys.argv[1], sys.argv[2].lower()
f = open(dirp, 'rb'); sig, ver, treesize = struct.unpack('<III', f.read(12))
hdr = 12 if ver == 1 else 28
f.seek(hdr); tree = f.read(treesize)
def cstr(b, i):
    e = b.index(b'\0', i); return b[i:e].decode(), e + 1
i = 0
while True:
    ext, i = cstr(tree, i)
    if not ext: break
    while True:
        path, i = cstr(tree, i)
        if not path: break
        while True:
            name, i = cstr(tree, i)
            if not name: break
            crc, pre, arch, off, ln, term = struct.unpack('<IHHIIH', tree[i:i+18]); i += 18 + pre
            full = (path.strip() + '/' if path.strip() else '') + name + '.' + ext
            if full.lower() == want:
                a = dirp.replace('_dir.vpk', '_%03d.vpk' % arch)
                g = open(a, 'rb'); g.seek(off); h = g.read(8 + 16 * 64)
                print(full, 'archive', arch, 'offset', off, 'len', ln, 'ident', h[:4], 'version', struct.unpack('<i', h[4:8])[0])
                for k in (0, 35, 40, 43, 44):
                    o, l, v, cc = struct.unpack('<iiiI', h[8+16*k:8+16*k+16])
                    print(' lump', k, 'ofs', o, 'len', l, 'ver', v, 'fourCC/uncompressed', cc)
                sys.exit()
print('not found')
