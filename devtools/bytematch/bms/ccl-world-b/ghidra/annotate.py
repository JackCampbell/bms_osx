#!/usr/bin/env python3
"""Make headless-Ghidra output of client.so readable: &UNK_/DAT_ addresses become string literals,
float values or map names, func_0x... become client.lnx.map names (with confidence) or PLT
imports, float-looking hex immediates get a comment. Ghidra maps the image at +0x10000.

usage: annotate.py in.c > out.c
"""
import re
import struct
import sys

from elftools.elf.elffile import ELFFile

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map'
BASE = 0x10000


def main():
    e = ELFFile(open(RETAIL, 'rb'))
    secs = [(s.name, s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
    syms = {}
    for s in e.get_section_by_name('.dynsym').iter_symbols():
        if s['st_value']:
            syms.setdefault(s['st_value'], s.name)
    for line in open(MAP):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t')
        a = int(f[0], 16)
        if a not in syms:
            c = float(f[3]) if len(f) > 3 and f[3] else 1.0
            syms[a] = f[1] + ('' if c >= 0.9 else '/*%.2f*/' % c)
    plt = {}
    relplt = e.get_section_by_name('.rel.plt')
    pltsec = e.get_section_by_name('.plt')
    ds = e.get_section(relplt['sh_link'])
    for i, r in enumerate(relplt.iter_relocations()):
        plt[pltsec['sh_addr'] + 16 * (i + 1)] = ds.get_symbol(r['r_info_sym']).name + '@plt'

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
            f = struct.unpack_from('<f', raw)[0]
            return '%s%s/*%g*/' % (m.group(1), m.group(0)[len(m.group(1)):], f)
        if a in syms:
            return m.group(1) + syms[a]
        return m.group(0)

    def rep_func(m):
        a = int(m.group(1), 16) - BASE
        return plt.get(a) or syms.get(a) or m.group(0)

    def rep_imm(m):
        v = int(m.group(1), 16)
        f = struct.unpack('<f', struct.pack('<I', v))[0]
        if 0x30000000 <= v <= 0x4f000000 or 0xb0000000 <= v <= 0xcf000000:
            return '%s/*%g*/' % (m.group(0), f)
        return m.group(0)

    for line in open(sys.argv[1]):
        line = re.sub(r'(&?)(?:UNK|DAT|PTR|s_[^_]*)_([0-9a-f]{8})', rep_addr, line)
        line = re.sub(r'(?:func|FUN)_(?:0x)?([0-9a-f]{8})', rep_func, line)
        line = re.sub(r'(?<![\w/])0x([0-9a-f]{8})(?![0-9a-f])', rep_imm, line)
        sys.stdout.write(line)


if __name__ == '__main__':
    main()
