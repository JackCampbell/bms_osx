#!/usr/bin/env python3
"""Print retail client.so constants: ro.py ADDR[:f|d|i|s|x<n>] ...  (default: float, double, int, string)."""
import struct, sys
from elftools.elf.elffile import ELFFile

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'


def main():
    e = ELFFile(open(RETAIL, 'rb'))
    secs = [(s.name, s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']

    def raw(a, n):
        for name, base, d in secs:
            if base <= a < base + len(d):
                return name, d[a - base:a - base + n]
        return None, b''
    for arg in sys.argv[1:]:
        a, _, kind = arg.partition(':')
        a = int(a, 16)
        sec, r = raw(a, 256)
        if kind.startswith('x'):
            n = int(kind[1:] or 16)
            print(f'{a:#x} {sec} {r[:n].hex(" ")}')
            continue
        f = struct.unpack_from('<f', r)[0]
        d = struct.unpack_from('<d', r)[0] if len(r) >= 8 else None
        i = struct.unpack_from('<i', r)[0]
        s = r.split(b'\0')[0]
        s = s.decode('latin1') if s and all(32 <= c < 127 for c in s) else ''
        print(f'{a:#x} {sec} f={f!r} d={d!r} i={i} s={s!r}')


if __name__ == '__main__':
    main()
