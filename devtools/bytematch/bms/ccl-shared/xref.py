#!/usr/bin/env python3
"""Direct call/jump sites (E8/E9 rel32) to given addresses in a retail module's .text.

usage: xref.py 0xADDR [...]   (RETAIL env selects the module; default client.so)
"""
import os, struct, sys
from elftools.elf.elffile import ELFFile

RETAIL = os.environ.get('RETAIL', '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so')
want = {int(a, 16) for a in sys.argv[1:]}
with open(RETAIL, 'rb') as f:
    t = ELFFile(f).get_section_by_name('.text')
    base, data = t['sh_addr'], t.data()
for i in range(len(data) - 5):
    if data[i] in (0xe8, 0xe9):
        tgt = base + i + 5 + struct.unpack_from('<i', data, i + 1)[0]
        if tgt in want:
            print(f'{base + i:#x} {"call" if data[i] == 0xe8 else "jmp"} {tgt:#x}')
