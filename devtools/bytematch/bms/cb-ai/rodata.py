#!/usr/bin/env python3
"""Print float/double/int at retail server_srv.so addresses: rodata.py 0xADDR [f|d|i|s] ..."""
import struct
import sys

from elftools.elf.elffile import ELFFile

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
e = ELFFile(open(SO, 'rb'))
secs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']


def at(a, n):
    for b, d in secs:
        if b <= a < b + len(d):
            return d[a - b:a - b + n]


args = sys.argv[1:]
i = 0
while i < len(args):
    a = int(args[i], 0)
    k = args[i + 1] if i + 1 < len(args) and args[i + 1] in 'fdis' else 'f'
    i += 2 if k != 'f' or (i + 1 < len(args) and args[i + 1] == 'f') else 1
    if k == 'f':
        print(hex(a), struct.unpack('<f', at(a, 4))[0])
    elif k == 'd':
        print(hex(a), struct.unpack('<d', at(a, 8))[0])
    elif k == 'i':
        print(hex(a), struct.unpack('<i', at(a, 4))[0])
    else:
        print(hex(a), at(a, 64).split(b'\0')[0])
