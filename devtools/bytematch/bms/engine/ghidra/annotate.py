#!/usr/bin/env python3
"""Make headless-Ghidra output of a retail module (RETAIL env, default engine_srv.so) readable: &UNK_/DAT_ addresses become string
literals or float values, func_0x... become symbol names, float-looking hex immediates get a
comment. Ghidra maps the image at +0x10000.

usage: annotate.py in.c > out.c
"""
import os, re, struct, subprocess, sys

from elftools.elf.elffile import ELFFile

RETAIL = os.environ.get('RETAIL', '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/engine_srv.so')
BASE = 0x10000


def main():
    e = ELFFile(open(RETAIL, 'rb'))
    secs = [(s.name, s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
    syms = {}
    for t in ('.symtab', '.dynsym'):
        for s in e.get_section_by_name(t).iter_symbols():
            if s['st_value']:
                syms.setdefault(s['st_value'], s.name)
    plt = {}
    relplt = e.get_section_by_name('.rel.plt')
    pltsec = e.get_section_by_name('.plt')
    if relplt and pltsec:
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

    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    try:
        import vt
        vts = vt.load()
    except ImportError:
        vts = {}
    slots = {}

    def slotname(cls, off):
        if cls not in slots:
            ents = vts.get('_ZTV%d%s' % (len(cls), cls), [])[2:]
            d = subprocess.run(['c++filt'], input='\n'.join(ents), capture_output=True, text=True).stdout.split('\n')
            slots[cls] = [x.split('(')[0] for x in d]
        L = slots[cls]
        return L[off // 4] if off % 4 == 0 and off // 4 < len(L) else None

    cls = None
    for line in open(sys.argv[1]):
        m = re.match(r'// ==== 0x[0-9a-f]+ (_ZN?K?(\d+)(\w+))', line)
        if m:
            n = int(m.group(2)); cls = m.group(3)[:n]
        if cls:
            def rep_v(mm):
                nm = slotname(cls, int(mm.group(2), 0))
                return mm.group(0) + ('/*%s*/' % nm if nm else '')
            line = re.sub(r'\*(param_1|this) \+ (0x[0-9a-f]+|\d+)\)', rep_v, line)
        line = re.sub(r'(&?)(?:UNK|DAT|s_[^_]*)_([0-9a-f]{8})', rep_addr, line)
        line = re.sub(r'func_0x([0-9a-f]{8})', rep_func, line)
        line = re.sub(r'(?<![\w/])0x([0-9a-f]{8})(?![0-9a-f])', rep_imm, line)
        sys.stdout.write(line)


if __name__ == '__main__':
    main()
