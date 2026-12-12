#!/usr/bin/env python3
"""List a BSP's static props near a pose. usage: sprp.py <map.bsp> x y z [radius] [yaw]
Prints index (r_DrawSpecificStaticProp number), distance, model, skin, flags, fade distances."""
import math
import struct
import sys


def props(path):
    data = open(path, 'rb').read()
    ident, version = struct.unpack_from('<4si', data, 0)
    off, length, _v, _c = struct.unpack_from('<iiii', data, 8 + 35 * 16)   # LUMP_GAME_LUMP = 35
    count, = struct.unpack_from('<i', data, off)
    for i in range(count):
        gid, flags, ver, goff, glen = struct.unpack_from('<4sHHii', data, off + 4 + i * 16)
        if gid[::-1] == b'sprp':
            break
    else:
        raise SystemExit('no sprp lump')
    p = goff
    n, = struct.unpack_from('<i', data, p); p += 4
    names = [data[p + k * 128:p + k * 128 + 128].split(b'\0')[0].decode() for k in range(n)]
    p += n * 128
    n, = struct.unpack_from('<i', data, p); p += 4 + n * 2
    n, = struct.unpack_from('<i', data, p); p += 4
    size = (goff + glen - p) // n if n else 0
    out = []
    for k in range(n):
        q = p + k * size
        x, y, z, pi, ya, ro = struct.unpack_from('<6f', data, q)
        mtype, fl, fln, solid, fla, skin = struct.unpack_from('<HHHBBi', data, q + 24)
        fmin, fmax = struct.unpack_from('<ff', data, q + 36)
        out.append(dict(index=k, pos=(x, y, z), ang=(pi, ya, ro), model=names[mtype], skin=skin, flags=fla,
                        fade=(fmin, fmax)))
    return ver, size, out


def main():
    ver, size, out = props(sys.argv[1])
    x, y, z = map(float, sys.argv[2:5])
    radius = float(sys.argv[5]) if len(sys.argv) > 5 else 1500
    yaw = float(sys.argv[6]) if len(sys.argv) > 6 else None
    print('sprp version %d, %d bytes per prop, %d props' % (ver, size, len(out)))
    for pr in out:
        dx, dy, dz = pr['pos'][0] - x, pr['pos'][1] - y, pr['pos'][2] - z
        d = math.sqrt(dx * dx + dy * dy + dz * dz)
        if d > radius:
            continue
        if yaw is not None:
            a = math.degrees(math.atan2(dy, dx)) - yaw
            a = (a + 180) % 360 - 180
            if abs(a) > 50:
                continue
        print('%5d %7.0f %-60s skin %d flags 0x%02x fade %.0f..%.0f pos %.0f %.0f %.0f' % (
            pr['index'], d, pr['model'], pr['skin'], pr['flags'], pr['fade'][0], pr['fade'][1], *pr['pos']))


if __name__ == '__main__':
    main()
