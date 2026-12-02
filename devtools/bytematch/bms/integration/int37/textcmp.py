#!/usr/bin/env python3
"""Integration 37: compare the arm64 __TEXT,__text bytes of every Mach-O file in two staged game trees.
usage: textcmp.py <old game dir> <new game dir>
Prints the file counts, the files whose __text differs (with sizes) and the files only in one tree."""
import os, struct, sys, hashlib
from pathlib import Path

def text_of(path):
    d = path.read_bytes()
    if len(d) < 8:
        return None
    magic = struct.unpack('>I', d[:4])[0]
    if magic in (0xcafebabe, 0xcafebabf):          # fat: pick arm64 (cputype 0x0100000c)
        n = struct.unpack('>I', d[4:8])[0]
        wide = magic == 0xcafebabf
        for i in range(n):
            if wide:
                ct, _, off, size = struct.unpack('>iiQQ', d[8 + i * 32:8 + i * 32 + 24])
            else:
                ct, _, off, size = struct.unpack('>iiII', d[8 + i * 20:8 + i * 20 + 16])
            if ct == 0x0100000c:
                return thin(d[off:off + size])
        return None
    return thin(d)

def thin(d):
    if struct.unpack('<I', d[:4])[0] != 0xfeedfacf:
        return None
    ncmds = struct.unpack('<I', d[16:20])[0]
    p = 32
    for _ in range(ncmds):
        cmd, size = struct.unpack('<II', d[p:p + 8])
        if cmd == 0x19:                                 # LC_SEGMENT_64
            nsects = struct.unpack('<I', d[p + 64:p + 68])[0]
            for s in range(nsects):
                q = p + 72 + s * 80
                sect, seg = d[q:q + 16].rstrip(b'\0'), d[q + 16:q + 32].rstrip(b'\0')
                if sect == b'__text' and seg == b'__TEXT':
                    _, ssize, off = struct.unpack('<QQI', d[q + 32:q + 52])
                    return d[off:off + ssize]
        p += size
    return None

def macho(root):
    out = {}
    for dp, dn, fn in os.walk(root):
        for f in fn:
            p = Path(dp) / f
            if p.is_symlink() or not p.is_file():
                continue
            with open(p, 'rb') as fh:
                head = fh.read(4)
            if head in (b'\xcf\xfa\xed\xfe', b'\xca\xfe\xba\xbe', b'\xca\xfe\xba\xbf'):
                out[str(p.relative_to(root))] = p
    return out

a, b = macho(Path(sys.argv[1])), macho(Path(sys.argv[2]))
print('%d and %d Mach-O files; only in one: %s' % (len(a), len(b), sorted(set(a) ^ set(b))))
diff, none = [], []
for k in sorted(set(a) & set(b)):
    ta, tb = text_of(a[k]), text_of(b[k])
    if ta is None or tb is None:
        none.append(k)
    elif ta != tb:
        diff.append('%s (%d -> %d bytes)' % (k, len(ta), len(tb)))
print('__text differs: %d' % len(diff))
for k in diff:
    print('  ' + k)
print('no arm64 __text read: %d %s' % (len(none), none))
