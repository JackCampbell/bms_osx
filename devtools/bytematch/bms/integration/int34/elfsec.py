#!/usr/bin/env python3
"""Compare two ELF32 objects section by section (name, size, bytes). usage: elfsec.py a.o b.o"""
import struct, sys
def secs(p):
    d = open(p, 'rb').read()
    shoff, = struct.unpack_from('<I', d, 0x20); shentsize, shnum, shstrndx = struct.unpack_from('<HHH', d, 0x2e)
    hdrs = [struct.unpack_from('<IIIIIIIIII', d, shoff + i * shentsize) for i in range(shnum)]
    stro = hdrs[shstrndx][4]
    out = {}
    for i, h in enumerate(hdrs):
        name = d[stro + h[0]:d.index(b'\0', stro + h[0])].decode()
        body = d[h[4]:h[4] + h[5]] if h[1] != 8 else b''
        out.setdefault(name, []).append(body)
    return out
a, b = secs(sys.argv[1]), secs(sys.argv[2])
for n in sorted(set(a) | set(b)):
    if a.get(n) != b.get(n):
        print('DIFF', n, [len(x) for x in a.get(n, [])], [len(x) for x in b.get(n, [])])
