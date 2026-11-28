"""Print the changelevel/landmark/player-start entities of BSPs stored in a VPK set: bspents.py <maps_dir.vpk> [map...]"""
import lzma, re, struct, sys
dirvpk, *want = sys.argv[1:]
base = dirvpk[:-len('_dir.vpk')]
with open(dirvpk, 'rb') as f:
    sig, ver, tree = struct.unpack('<III', f.read(12)); f.read(16 if ver == 2 else 0)
    def cstr():
        b = bytearray()
        while (c := f.read(1)) != b'\0': b += c
        return b.decode('latin1')
    items = {}
    while (ext := cstr()):
        while (d := cstr()):
            while (n := cstr()):
                crc, pre, arc, off, ln, term = struct.unpack('<IHHIIH', f.read(18)); f.read(pre)
                if ext == 'bsp': items[n] = (arc, off, ln)
for name in sorted(want or items):
    arc, off, ln = items[name]
    with open(f"{base}_{arc:03d}.vpk", 'rb') as g:
        g.seek(off); hdr = g.read(8 + 64 * 16)
        lofs, llen = struct.unpack_from('<ii', hdr, 8)
        g.seek(off + lofs); raw = g.read(llen)
        if raw[:4] == b'LZMA':  # Source LZMA lump: 'LZMA', actual size, lzma size, 5 property bytes
            size, = struct.unpack_from('<I', raw, 4)
            filt = lzma._decode_filter_properties(lzma.FILTER_LZMA1, raw[12:17])
            raw = lzma.LZMADecompressor(lzma.FORMAT_RAW, filters=[filt]).decompress(raw[17:], size)
        ents = raw.decode('latin1')
    print(f"== {name}")
    for block in re.findall(r'\{[^{}]*\}', ents):
        kv = dict(re.findall(r'"([^"]*)"\s+"([^"]*)"', block))
        c = kv.get('classname', '')
        if c in ('trigger_changelevel', 'info_landmark', 'info_player_start') or 'changelevel' in block.lower() and c.startswith('logic'):
            print('  ', c, {k: v for k, v in kv.items() if k in ('targetname', 'map', 'landmark', 'origin', 'spawnflags', 'StartDisabled', 'model', 'angles')})
