#!/usr/bin/env python3
"""usage: slot.py <Class> <byte offset> [...]  -> the retail vtable entry of Class at each offset
(as Ghidra prints it: `*(code **)(*p + 0x120)`), demangled; read from server_srv.so 26713286."""
import struct
import subprocess
import sys

from elftools.elf.elffile import ELFFile

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
f = open(SO, 'rb')
e = ELFFile(f)
syms = {}
addr2 = {}
for s in e.get_section_by_name('.symtab').iter_symbols():
    if s['st_value']:
        syms[s.name] = s['st_value']
        if s['st_info']['type'] == 'STT_FUNC':
            addr2.setdefault(s['st_value'], s.name)


def read(addr, n):
    for sec in e.iter_sections():
        a = sec['sh_addr']
        if a <= addr < a + sec['sh_size'] and sec['sh_type'] != 'SHT_NOBITS':
            return sec.data()[addr - a:addr - a + n]
    return b'\0' * n


cls = sys.argv[1]
vt = syms.get('_ZTV%d%s' % (len(cls), cls))
if vt is None:
    sys.exit('no vtable for ' + cls)
names = []
for off in sys.argv[2:]:
    o = int(off, 0)
    p = struct.unpack('<I', read(vt + 8 + o, 4))[0]
    names.append((o, addr2.get(p, hex(p))))
dem = subprocess.run(['c++filt'], input='\n'.join(n for _, n in names), capture_output=True, text=True).stdout.split('\n')
for (o, _), d in zip(names, dem):
    print('%5d 0x%04x %s' % (o // 4, o, d))
