#!/usr/bin/env python3
"""Make headless-Ghidra output (DecompList.java) of a stripped UI module readable: &UNK_/DAT_
addresses become string literals or float values, func_0x... become names from the symbol-port map,
PLT entries or dynsym. Ghidra maps the image at +0x10000.

usage: gannot.py <module> in.c > out.c       (module: GameUI, GameUI2, vguimatsurface, ...)
"""
import csv, os, re, struct, sys

from elftools.elf.elffile import ELFFile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import r3names

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
MAPS = os.environ.get('MAPS', '/Volumes/Storage/sco/bms-survey/symbols/out/26713286')
BASE = 0x10000


def main():
    mod, src = sys.argv[1:3]
    e = ELFFile(open(os.path.join(BIN, mod + '.so'), 'rb'))
    secs = [(s.name, s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
    syms = {}
    for s in e.get_section_by_name('.dynsym').iter_symbols():
        if s['st_value']:
            syms.setdefault(s['st_value'], s.name)
    for r in csv.DictReader(open(os.path.join(MAPS, mod + '.lnx.csv'))):
        n = r['demangled'] or r['hint_name']
        if n:
            syms[int(r['address'], 16)] = n.split('(')[0]
    for a, (n, _, _) in r3names.load(mod).items():
        syms[a] = n.split('(')[0]
    relplt, pltsec = e.get_section_by_name('.rel.plt'), e.get_section_by_name('.plt')
    ds = e.get_section(relplt['sh_link'])
    for i, r in enumerate(relplt.iter_relocations()):
        syms[pltsec['sh_addr'] + 16 * (i + 1)] = ds.get_symbol(r['r_info_sym']).name + '@plt'

    def lookup(a):
        for name, base, data in secs:
            if base <= a < base + len(data):
                return name, data[a - base:a - base + 256]
        return None, None

    def rep_addr(m):
        a = int(m.group(2), 16) - BASE
        name, raw = lookup(a)
        if name == '.rodata':
            s = raw.split(b'\0')[0]
            if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10) for c in s):
                return m.group(1) + '"' + s.decode().replace('\n', '\\n').replace('\t', '\\t') + '"'
            return '%s/*%g*/' % (m.group(0), struct.unpack_from('<f', raw)[0])
        return m.group(1) + syms[a] if a in syms else m.group(0)

    def rep_func(m):
        return syms.get(int(m.group(1), 16) - BASE) or m.group(0)


    def rep_imm(m):
        v = int(m.group(1), 16)
        if 0x30000000 <= v <= 0x4f000000 or 0xb0000000 <= v <= 0xcf000000:
            return '%s/*%g*/' % (m.group(0), struct.unpack('<f', struct.pack('<I', v))[0])
        return m.group(0)

    for line in open(src):
        line = re.sub(r'(&?)(?:UNK|DAT|PTR|s_[^_]*)_([0-9a-f]{8})', rep_addr, line)
        line = re.sub(r'(?:func|FUN)_0*([0-9a-f]{5,8})\b', rep_func, line)
        line = re.sub(r'(?<![\w/])0x([0-9a-f]{8})(?![0-9a-f])', rep_imm, line)
        sys.stdout.write(line)


if __name__ == '__main__':
    main()
