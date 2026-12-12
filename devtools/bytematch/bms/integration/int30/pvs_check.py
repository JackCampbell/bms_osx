#!/usr/bin/env python3
"""Integration 30: can a player who presses a level change button be refused for the landmark's PVS?

usage: pvs_check.py <bms_maps_dir.vpk (read)> <map> <landmark> <button model number> <button origin "x y z"> [reach]
CChangeLevel::ChangeLevelNow refuses ("Player isn't in the landmark's PVS") when the player's bounds touch no leaf
whose cluster the landmark's cluster sees (a map without trigger_transition volumes). This reads the map's BSP tree
and visibility lump and runs that test for every standing position from which the button is in +use range: the hull
(-16 -16 0)-(16 16 72) on a 4-unit grid, eye (origin + 64) within 80 units of the button's box, hull centre in no
solid leaf. A larger reach (grid 8 units) covers where a player could get to in the second between the press and the
ChangeLevel; it counts every position outside solid, walkable or not. The engine reads the same lumps on every
platform.
"""
import lzma
import struct
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'macos/parity'))
import vpk  # noqa: E402

CONTENTS_SOLID = 1


def main():
    if len(sys.argv) not in (6, 7):
        sys.exit(__doc__)
    archive, mapname, landmark, model = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
    origin = [float(v) for v in sys.argv[5].split()]
    reach = int(sys.argv[6]) if len(sys.argv) == 7 else 80
    step = 4 if reach <= 80 else 8
    data = vpk.Archive(archive).read('maps/%s.bsp' % mapname)

    def lump(number):
        offset, length, version, _ = struct.unpack_from('<IIII', data, 8 + 16 * number)
        body = data[offset:offset + length]
        if body[:4] == b'LZMA':
            actual, packed = struct.unpack_from('<II', body, 4)
            body = lzma.LZMADecompressor(lzma.FORMAT_ALONE).decompress(
                body[12:17] + struct.pack('<Q', actual) + body[17:17 + packed])
        return body, version

    planes = [struct.unpack_from('<4fi', lump(1)[0], 20 * i) for i in range(len(lump(1)[0]) // 20)]
    raw = lump(5)[0]
    nodes = [struct.unpack_from('<3i', raw, 32 * i) for i in range(len(raw) // 32)]
    raw, version = lump(10)
    size = 32 if version >= 1 else 56
    leafs = [struct.unpack_from('<ih', raw, size * i) for i in range(len(raw) // size)]
    vis = lump(4)[0]
    clusters = struct.unpack_from('<i', vis, 0)[0]

    def pvs(cluster):
        position = struct.unpack_from('<i', vis, 4 + 8 * cluster)[0]
        seen, current = set(), 0
        while current < clusters:
            if vis[position] == 0:
                current += 8 * vis[position + 1]
                position += 2
                continue
            seen.update(current + bit for bit in range(8) if vis[position] >> bit & 1)
            current += 8
            position += 1
        return seen

    def leaf_of(point, head=0):
        node = head
        while node >= 0:
            plane, front, back = nodes[node]
            nx, ny, nz, dist, _ = planes[plane]
            node = front if nx * point[0] + ny * point[1] + nz * point[2] - dist >= 0 else back
        return leafs[-1 - node]

    def box_leafs(mins, maxs, node=0):
        if node < 0:
            yield leafs[-1 - node]
            return
        plane, front, back = nodes[node]
        normal, dist = planes[plane][:3], planes[plane][3]
        low = sum(n * (mins[k] if n >= 0 else maxs[k]) for k, n in enumerate(normal))
        high = sum(n * (maxs[k] if n >= 0 else mins[k]) for k, n in enumerate(normal))
        if high - dist >= 0:
            yield from box_leafs(mins, maxs, front)
        if low - dist < 0:
            yield from box_leafs(mins, maxs, back)

    text = lump(0)[0].decode('latin-1')
    import re
    mark = None
    for block in re.findall(r'\{(.*?)\n\}', text, re.S):
        entity = dict(re.findall(r'"([^"]*)"\s+"([^"]*)"', block))
        if entity.get('targetname') == landmark and entity.get('classname') == 'info_landmark':
            mark = [float(v) for v in entity['origin'].split()]
    assert mark, 'no landmark'
    cluster = leaf_of(mark)[1]
    seen = pvs(cluster)
    mins, maxs = [struct.unpack_from('<3f', lump(14)[0], 48 * model + k) for k in (0, 12)]
    low = [origin[k] + mins[k] for k in range(3)]
    high = [origin[k] + maxs[k] for k in range(3)]
    print('landmark %s at %s: cluster %d, sees %d of %d clusters' % (landmark, mark, cluster, len(seen), clusters))
    print('button box %s - %s' % ([round(v) for v in low], [round(v) for v in high]))
    total = inside = 0
    outside = []
    ranges = [range(int(low[k]) - reach - 16, int(high[k]) + reach + 17, step) for k in (0, 1)]
    zs = range(int(low[2]) - 64 - 80, int(high[2]) - 64 + 81, step)
    for x in ranges[0]:
        for y in ranges[1]:
            for z in zs:
                eye = (x, y, z + 64)
                if sum(max(low[k] - eye[k], 0, eye[k] - high[k]) ** 2 for k in range(3)) > reach ** 2:
                    continue
                if any(leaf_of(p)[0] & CONTENTS_SOLID for p in ((x, y, z + 1), (x, y, z + 36), eye)):
                    continue
                total += 1
                box = box_leafs((x - 16, y - 16, z), (x + 16, y + 16, z + 72))
                if any(c in seen for _, c in box if c >= 0):
                    inside += 1
                else:
                    outside.append((x, y, z))
    print('positions within %d units outside solid: %d; in the landmark PVS: %d; refused: %d' % (reach, total, inside, len(outside)))
    if outside:
        print('refused examples: %s' % outside[:10])
    return 0


if __name__ == '__main__':
    sys.exit(main())
