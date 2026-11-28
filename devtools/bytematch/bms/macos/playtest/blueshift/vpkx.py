"""Extract files whose path matches one of the given prefixes from a VPK set: vpkx.py <dir.vpk> <outdir> <prefix>..."""
import os, struct, sys
dirvpk, out, *prefixes = sys.argv[1:]
base = dirvpk[:-len('_dir.vpk')]
with open(dirvpk, 'rb') as f:
    sig, ver, tree = struct.unpack('<III', f.read(12))
    hdr = 12 + (16 if ver == 2 else 0)
    f.read(hdr - 12)
    def cstr():
        b = bytearray()
        while (c := f.read(1)) != b'\0': b += c
        return b.decode('latin1')
    items = []
    while (ext := cstr()):
        while (d := cstr()):
            while (n := cstr()):
                crc, pre, arc, off, ln, term = struct.unpack('<IHHIIH', f.read(18))
                preload = f.read(pre)
                p = (d.strip() + '/' if d.strip() else '') + n + ('.' + ext if ext.strip() else '')
                items.append((p, arc, off, ln, preload))
for p, arc, off, ln, preload in items:
    if not any(p.startswith(x) for x in prefixes): continue
    if arc == 0x7fff:
        with open(dirvpk, 'rb') as g: g.seek(hdr + tree + off); data = g.read(ln)
    else:
        with open(f"{base}_{arc:03d}.vpk", 'rb') as g: g.seek(off); data = g.read(ln)
    dest = os.path.join(out, p)
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    open(dest, 'wb').write(preload + data)
    print(dest)
