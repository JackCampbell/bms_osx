#!/usr/bin/env python3
"""Print retail client.so floats/doubles/wide strings at addresses.  usage: rofloat.py [-d|-w] 0xaddr ..."""
import struct, sys
from elftools.elf.elffile import ELFFile
import lane
f = ELFFile(open(lane.RETAIL, 'rb'))
mode = 'f'
for a in sys.argv[1:]:
    if a in ('-d', '-w', '-f'):
        mode = a[1]; continue
    a = int(a, 16)
    for s in f.iter_sections():
        if s['sh_addr'] <= a < s['sh_addr'] + s['sh_size'] and s['sh_type'] != 'SHT_NOBITS':
            d = s.data()[a - s['sh_addr']:]
            if mode == 'f':
                print(hex(a), struct.unpack('<f', d[:4])[0], d[:4].hex())
            elif mode == 'd':
                print(hex(a), struct.unpack('<d', d[:8])[0])
            else:
                out = []
                for i in range(0, 400, 4):
                    c = struct.unpack('<I', d[i:i + 4])[0]
                    if c == 0:
                        break
                    out.append(chr(c))
                print(hex(a), repr(''.join(out)))
            break
