#!/usr/bin/env python3
"""Name retail client.so data and GOT slots from our objects' relocations.

For every function of OBJDIR whose symbol the client map names (confidence >= 0.9) with the same
size, each relocation (R_386_GOT32[X] / R_386_GOTOFF / R_386_32) is aligned with the retail
instruction bytes at the same offset: GOT32 gives the GOT slot (and its RELATIVE target), GOTOFF
the data address directly. Output: JSON {hex addr: symbol} in CACHE (votes, majority wins).

usage: gotmap.py --build OBJDIR      |   gotmap.py ADDR ...
"""
import collections, json, os, struct, subprocess, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map'
CACHE = '/Volumes/Storage/sco/bms-survey/ccl-npc-weapons-scratch/gotmap.json'
R_386_32, R_386_GOT32, R_386_GOTOFF, R_386_GOT32X = 1, 3, 9, 43


def retail():
    e = ELFFile(open(RETAIL, 'rb'))
    segs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
    got = e.get_section_by_name('.got.plt') or e.get_section_by_name('.got')
    gotbase = e.get_section_by_name('.got.plt')['sh_addr']
    rel = {}
    for s in e.iter_sections():
        if isinstance(s, RelocationSection):
            for r in s.iter_relocations():
                rel[r['r_offset']] = r['r_info_type']

    def rd(a, n):
        for b, d in segs:
            if b <= a and a + n <= b + len(d):
                return d[a - b:a - b + n]
        return None
    return rd, gotbase, rel


def build(objdir):
    rd, gotbase, rrel = retail()
    names = {}
    for line in open(MAP):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t')
        if len(f) > 3 and f[3] and float(f[3]) >= 0.9:
            names.setdefault(f[1], (int(f[0], 16), int(f[2])))
    votes = collections.defaultdict(collections.Counter)
    for fn in sorted(os.listdir(objdir)):
        if not fn.endswith('.o'):
            continue
        with open(os.path.join(objdir, fn), 'rb') as fh:
            e = ELFFile(fh)
            st = e.get_section_by_name('.symtab')
            syms = list(st.iter_symbols())
            rels = collections.defaultdict(list)
            for s in e.iter_sections():
                if isinstance(s, RelocationSection) and s['sh_info']:
                    for r in s.iter_relocations():
                        rels[s['sh_info']].append((r['r_offset'], r['r_info_type'], syms[r['r_info_sym']]))
            for sym in syms:
                if sym['st_info']['type'] != 'STT_FUNC' or not sym['st_size'] or sym.name not in names:
                    continue
                ra, rs = names[sym.name]
                if rs != sym['st_size']:
                    continue
                code = rd(ra, rs)
                if code is None:
                    continue
                for off, typ, tgt in rels.get(sym['st_shndx'], []):
                    rel = off - sym['st_value']
                    if not (0 <= rel <= rs - 4):
                        continue
                    tname = tgt.name
                    if not tname and tgt['st_info']['type'] == 'STT_SECTION':
                        continue
                    v = struct.unpack_from('<i', code, rel)[0]
                    if typ in (R_386_GOT32, R_386_GOT32X):
                        slot = gotbase + v
                        p = rd(slot, 4)
                        if p and rrel.get(slot) == 8:
                            votes[struct.unpack('<I', p)[0]][tname] += 1
                        votes[slot][tname + '@GOT'] += 1
                    elif typ == R_386_GOTOFF:
                        votes[(gotbase + v) & 0xffffffff][tname] += 1
    out = {hex(a): c.most_common(1)[0][0] for a, c in votes.items()}
    json.dump(out, open(CACHE, 'w'))
    print(len(out), 'addresses named')


def main():
    if sys.argv[1] == '--build':
        build(sys.argv[2])
        return
    m = json.load(open(CACHE))
    for a in sys.argv[1:]:
        a = int(a, 16)
        n = m.get(hex(a))
        d = subprocess.run(['c++filt'], input=n or '', capture_output=True, text=True).stdout.strip() if n else None
        print(hex(a), d)


if __name__ == '__main__':
    main()
