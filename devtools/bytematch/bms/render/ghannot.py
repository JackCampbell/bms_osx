#!/usr/bin/env python3
"""Make headless-Ghidra output of a render module readable (after bms-cb-npc1's annotate.py):
&UNK_/DAT_ addresses become string literals, float values or map names, func_0x... become
symbol names, float-looking hex immediates get a comment. Ghidra maps the image at +0x10000.

IMaterialVar calls on params[...] get the slot name; with --vars <header>:<struct>:<param>,
<param>[i] is annotated with the struct's i-th int field (Vars_t structs of int indices).

usage: ghannot.py <module.so> <name map> in.c [--vars header:struct:param] > out.c
"""
import os, re, struct, sys
from elftools.elf.elffile import ELFFile

BASE = 0x10000


def main():
    so, mp, src = sys.argv[1:4]
    fields, vparam = [], None
    if '--vars' in sys.argv:
        hdr, sname, vparam = sys.argv[sys.argv.index('--vars') + 1].split(':')
        txt = open(hdr, encoding='latin-1').read()
        body = re.search(r'struct\s+' + sname + r'\b[^{]*\{(.*?)\n\};', txt, re.S).group(1)
        fields = re.findall(r'^\s*(?:int|float|bool)\s+(\w+)\s*;', body, re.M)
    slots = {}
    tsv = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'slots_26713286.tsv')
    for line in open(tsv):
        c, i, sig = line.rstrip('\n').split('\t')[:3]
        if c == 'IMaterialVar':
            slots[int(i) * 4] = sig.split('(')[0].split('::')[-1]
    e = ELFFile(open(so, 'rb'))
    secs = [(s.name, s['sh_addr'], s.data()) for s in e.iter_sections()
            if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
    syms = {}
    for line in open(mp):
        p = line.split('\t')
        if len(p) >= 2 and p[0].startswith('0x'):
            syms[int(p[0], 16)] = p[1]
    for s in e.get_section_by_name('.dynsym').iter_symbols():
        if s['st_value']:
            syms.setdefault(s['st_value'], s.name)
    plt = {}
    relplt, pltsec = e.get_section_by_name('.rel.plt'), e.get_section_by_name('.plt')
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

    def rep_var(m):
        k = int(m.group(1), 0)
        return m.group(0) + ('/*%s*/' % fields[k] if k < len(fields) else '')

    def rep_slot(m):
        nm = slots.get(int(m.group(2), 16))
        return m.group(0) + ('/*%s*/' % nm if nm else '')

    for line in open(src):
        if vparam:
            line = re.sub(re.escape(vparam) + r'\[(0x[0-9a-f]+|\d+)\]', rep_var, line)
        line = re.sub(r'\(\*\*\(code \*\*\)\(\*(?:\(int \*\))?(param_2\[[^\]]+\]\]?|\(int \*\)param_2\[[^)]*\]) \+ (0x[0-9a-f]+)\)\)', rep_slot, line)
        line = re.sub(r'(&?)(?:UNK|DAT|s_[^_]*)_([0-9a-f]{8})', rep_addr, line)
        line = re.sub(r'func_0x([0-9a-f]{8})', rep_func, line)
        line = re.sub(r'(?<![\w/])0x([0-9a-f]{8})(?![0-9a-f])', rep_imm, line)
        sys.stdout.write(line)


if __name__ == '__main__':
    main()
