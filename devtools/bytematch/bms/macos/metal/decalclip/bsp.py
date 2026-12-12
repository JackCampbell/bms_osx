#!/usr/bin/env python3
"""Lane bms-r13-decalclip: extract a map from the BMS VPKs and list overlays/texdata matching a word."""
import struct, sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'parity'))
import vpk

G = Path('/Volumes/Expansion/mac-ports/blackmesa-work/int38/mac-game/game/bms')

def extract(name, out):
    a = vpk.Archive(G / 'bms_maps_dir.vpk')
    data = a.read('maps/%s.bsp' % name)
    Path(out).write_bytes(data)
    return data

def lump(data, i):
    off, ln, ver, _ = struct.unpack_from('<iiii', data, 8 + 16 * i)
    return data[off:off + ln], ver

def strings(data):
    tab, _ = lump(data, 44)
    sd, _ = lump(data, 43)
    offs = struct.unpack('<%di' % (len(tab) // 4), tab)
    return [sd[o:sd.index(b'\0', o)].decode() for o in offs]

def texdata(data):
    td, _ = lump(data, 2)
    names = strings(data)
    out = []
    for k in range(len(td) // 32):
        vals = struct.unpack_from('<3fiiiii', td, k * 32)
        out.append(names[vals[3]])
    return out

def texinfo(data):
    ti, _ = lump(data, 6)
    out = []
    for k in range(len(ti) // 72):
        v = struct.unpack_from('<16fii', ti, k * 72)
        out.append((v[16], v[17]))  # flags, texdata
    return out

def overlays(data):
    ov, ver = lump(data, 45)
    size = 352
    out = []
    for k in range(len(ov) // size):
        b = ov[k * size:(k + 1) * size]
        oid, tex, facecount = struct.unpack_from('<ihH', b, 0)
        faces = struct.unpack_from('<64i', b, 8)[:facecount & 0x3fff]
        u0, u1, v0, v1 = struct.unpack_from('<4f', b, 8 + 256)
        uvp = [struct.unpack_from('<3f', b, 8 + 256 + 16 + 12 * j) for j in range(4)]
        origin = struct.unpack_from('<3f', b, 8 + 256 + 16 + 48)
        normal = struct.unpack_from('<3f', b, 8 + 256 + 16 + 60)
        out.append(dict(id=oid, texinfo=tex, faces=faces, origin=origin, normal=normal, uvp=uvp, renderorder=facecount >> 14))
    return out

if __name__ == '__main__':
    name, word = sys.argv[1], sys.argv[2].lower()
    p = Path(sys.argv[3]) if len(sys.argv) > 3 else None
    data = p.read_bytes() if p and p.exists() else extract(name, p)
    tds = texdata(data); tis = texinfo(data)
    print('texdata matches:', [ (i, n) for i, n in enumerate(tds) if word in n.lower()])
    for o in overlays(data):
        mat = tds[tis[o['texinfo']][1]]
        if word in mat.lower():
            print(o['id'], mat, 'origin=%.1f %.1f %.1f' % o['origin'], 'normal=%.2f %.2f %.2f' % o['normal'], 'faces', o['faces'], 'order', o['renderorder'])
