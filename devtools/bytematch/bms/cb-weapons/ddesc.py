#!/usr/bin/env python3
"""Dump a class's retail datadesc from server_srv.so (DataMapInit<CLASS>'s static dataDesc array).

usage: ddesc.py CLASS [...]

One line per entry: offset, field type, name, count, flags, external (key/input) name, embedded datamap
or save/restore ops symbol, input function symbol.
"""
import struct, sys
from elftools.elf.elffile import ELFFile

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
TYPES = ('VOID FLOAT STRING VECTOR QUATERNION INTEGER BOOLEAN SHORT CHARACTER COLOR32 EMBEDDED CUSTOM '
         'CLASSPTR EHANDLE EDICT POSITION_VECTOR TIME TICK MODELNAME SOUNDNAME INPUT FUNCTION VMATRIX '
         'VMATRIX_WORLDSPACE MATRIX3X4_WORLDSPACE INTERVAL MODELINDEX MATERIALINDEX VECTOR2D').split()
FLAGS = {1: 'GLOBAL', 2: 'SAVE', 4: 'KEY', 8: 'INPUT', 16: 'OUTPUT', 32: 'FUNCTIONTABLE', 64: 'PTR',
         128: 'OVERRIDE', 256: 'INSENDTABLE', 512: 'PRIVATE', 1024: 'NOERRORCHECK', 2048: 'MODELINDEX',
         4096: 'INDEX', 8192: 'VIEW_OTHER_PLAYER', 16384: 'VIEW_OWN_TEAM', 32768: 'VIEW_NEVER'}
ENTRY = 56


def main():
    e = ELFFile(open(SO, 'rb'))
    st = e.get_section_by_name('.symtab')
    byaddr, byname = {}, {}
    for s in st.iter_symbols():
        if s['st_value']:
            byaddr.setdefault(s['st_value'], s.name)
            byname[s.name] = s

    def rd(a, n):
        for sec in e.iter_sections():
            if sec['sh_addr'] and sec['sh_addr'] <= a < sec['sh_addr'] + sec['sh_size'] and sec['sh_type'] != 'SHT_NOBITS':
                return sec.data()[a - sec['sh_addr']:a - sec['sh_addr'] + n]

    def cstr(a):
        d = rd(a, 200) if a else None
        return d[:d.index(b'\0')].decode('latin1') if d else None

    for cls in sys.argv[1:]:
        key = '_ZZ11DataMapInitI%d%sEP9datamap_tPT_E8dataDesc' % (len(cls), cls)
        s = byname.get(key)
        if not s:
            print(cls, 'no dataDesc symbol'); continue
        d = rd(s['st_value'], s['st_size'])
        print('== %s: %d entries' % (cls, s['st_size'] // ENTRY - 1))
        for i in range(1, s['st_size'] // ENTRY):
            f = struct.unpack_from('<IIIIHHIIIIII', d, i * ENTRY)
            ftype, name, off, _packed, cnt, flags, ext, ops, fn, adj, td = f[:11]
            fl = '|'.join(v for k, v in FLAGS.items() if flags & k)
            extra = byaddr.get(td) if td else (byaddr.get(ops) if ops else '')
            print('  0x%04x %-14s %-28s x%-3d %-16s %-28s %s %s' % (
                off, TYPES[ftype] if ftype < len(TYPES) else ftype, cstr(name), cnt, fl, cstr(ext) or '',
                extra or '', byaddr.get(fn, '') if fn else ''))


main()
