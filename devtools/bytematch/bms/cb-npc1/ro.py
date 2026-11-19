#!/usr/bin/env python3
"""Print retail .rodata constants as float/double/int/string.

usage: ro.py OFFSET [...]    OFFSET is '.rodata+0x1234' style (as rdis.py prints) or an absolute address
"""
import struct, sys

from elftools.elf.elffile import ELFFile

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'


def main():
    e = ELFFile(open(RETAIL, 'rb'))
    secs = {s.name: (s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS'}
    for arg in sys.argv[1:]:
        if '+' in arg:
            name, off = arg.split('+')
            base, data = secs[name]
            a = base + int(off, 16)
        else:
            a = int(arg, 16)
        for name, (base, data) in secs.items():
            if base <= a < base + len(data):
                o = a - base
                raw = data[o:o + 16]
                f = struct.unpack_from('<f', raw)[0]
                d = struct.unpack_from('<d', raw)[0] if len(raw) >= 8 else None
                i = struct.unpack_from('<I', raw)[0]
                s = raw.split(b'\0')[0]
                print(f'{arg:20} {a:#x} float={f!r} int={i:#x} double={d!r} str={s[:16]!r}')
                break


if __name__ == '__main__':
    main()
