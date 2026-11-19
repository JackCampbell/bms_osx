#!/usr/bin/env python3
"""Read constants from server_srv.so by virtual address.

usage: rd.py ADDR [f|d|i|s|x] [count]     (float, double, int32, C string, hex bytes)
ADDR may be an expression such as 0xf71ff4-0x3581cc (GOT base minus displacement).
"""
import struct, sys
from elftools.elf.elffile import ELFFile

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'


def main():
    addr = eval(sys.argv[1])
    fmt = sys.argv[2] if len(sys.argv) > 2 else 'f'
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    e = ELFFile(open(SO, 'rb'))
    for s in e.iter_sections():
        a = s['sh_addr']
        if a and a <= addr < a + s['sh_size'] and s['sh_type'] != 'SHT_NOBITS':
            d = s.data()[addr - a:]
            break
    else:
        sys.exit('address not in a loaded section')
    if fmt == 's':
        print(repr(d[:d.index(b'\0')].decode('latin1')))
    elif fmt == 'x':
        print(d[:n].hex(' '))
    else:
        sz = {'f': 4, 'd': 8, 'i': 4}[fmt]
        c = {'f': 'f', 'd': 'd', 'i': 'i'}[fmt]
        print(' '.join(repr(struct.unpack_from('<' + c, d, k * sz)[0]) for k in range(n)))


if __name__ == '__main__':
    main()
