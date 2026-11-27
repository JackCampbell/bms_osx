#!/usr/bin/env python3
"""Classify server_srv unnamed rows vs retail .symtab.

For each: clone-suffix of a retail symbol (compiler numbering), retail inlined the
body into a named caller, identical-body alias of another class, or no retail symbol.
"""
import collections, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
LINUX = os.path.normpath(os.path.join(HERE, '..', 'linux'))
sys.path.insert(0, LINUX)
from elftools.elf.elffile import ELFFile
import fnmatch_named as F

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
RES = '/Volumes/Expansion/mac-ports/blackmesa-work/int14/int14-final-res/server_srv.json'
OBJS = '/Volumes/Expansion/mac-ports/blackmesa-work/bms-r10-unnamed2/objs/game_server_obj_int3-i3_srv_server_bms'
CLONE = re.compile(r'\.(part|isra|constprop|clone)\.\d+')
OUT = '/Volumes/Storage/sco/bms-survey/bms-r10-unnamed2-scratch/server_srv-class.tsv'


def retail_syms(path):
    e = ELFFile(open(path, 'rb'))
    out = []
    t = e.get_section_by_name('.symtab')
    for s in t.iter_symbols():
        if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and s['st_shndx'] != 'SHN_UNDEF':
            out.append((s.name, s['st_value'], s['st_size']))
    return out


def main():
    rows = [r for r in json.load(open(RES)) if r['status'] == 'unnamed']
    R = F.load_retail(RETAIL)
    syms = retail_syms(RETAIL)
    byname = {n: (a, sz) for n, a, sz in syms}
    bystem = collections.defaultdict(list)
    bysize = collections.defaultdict(list)
    for n, a, sz in syms:
        bystem[CLONE.sub('', n)].append((n, a, sz))
        bysize[sz].append((n, a))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    print('name\tsize\tobj\tkind\tevidence')
    for r in sorted(rows, key=lambda x: -x['size']):
        n, sz, obj = r['name'], r['size'], r['obj']
        stem = CLONE.sub('', n)
        copies = bystem.get(stem, [])
        parent = byname.get(stem) if stem != n else None
        path = os.path.join(OBJS, obj)
        fn = None
        if os.path.exists(path):
            for f in F.obj_functions(path):
                if f['name'] == n:
                    fn = f
                    break
        um = sum(fn['mask']) if fn else 0
        same = []
        if fn and um >= 12:
            for nm, ad in bysize.get(sz, ()):
                rb = F.retail_bytes(R, ad, sz)
                if rb is not None and F.masked_eq(rb, fn['code'], fn['mask']):
                    same.append((nm, ad))
        kind = 'no-retail-name'
        ev = []
        if copies:
            near = [c for c in copies if c[2] == sz]
            if near:
                kind = 'clone-suffix'
                ev.append('retail %s %dB @ %s' % (near[0][0], near[0][2], hex(near[0][1])))
            else:
                kind = 'clone-size-diff'
                c = max(copies, key=lambda x: x[2])
                ev.append('retail %s %dB vs ours %dB @ %s' % (c[0], c[2], sz, hex(c[1])))
        if parent:
            ev.append('parent %s %dB @ %s' % (stem, parent[1], hex(parent[0])))
        if same:
            names = [s[0] for s in same[:4]]
            if n not in names:
                if kind == 'no-retail-name':
                    kind = 'body-alias' if len(same) >= 1 else kind
                ev.append('masked-eq ' + ','.join('%s@%s' % (nm, hex(ad)) for nm, ad in same[:3]))
        elif fn and um >= 12 and kind == 'no-retail-name':
            found = F.find_all(R['text'], fn['code'], fn['mask'], limit=2)
            if found:
                kind = 'inlined-or-unnamed-text'
                ev.append('text hits at ' + ','.join(hex(R['base'] + b) for b in found))
            else:
                kind = 'extra-no-body'
                ev.append('no same-size masked hit, unmasked=%d' % um)
        if not ev:
            ev.append('no retail symbol of this name')
        print('\t'.join([n, str(sz), obj, kind, '; '.join(ev)]))


if __name__ == '__main__':
    main()
