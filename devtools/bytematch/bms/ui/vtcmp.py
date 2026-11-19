#!/usr/bin/env python3
"""Side-by-side vtable of one class: retail (layouts lane extraction) against ours (object file).

usage: vtcmp.py <module> <class> <obj.o> [--res result.json ...] [--table N] [--obj-cls NAME]

Retail slot names come from, in order: our compiled functions found byte-exact at exactly that
address (fnmatch_named.py results passed with --res), then the symbol-port map (with its
confidence). Our slots are the relocation targets of _ZTV<class> in the object. Slots are
aligned with difflib on demangled method names, so inserted/removed slots stand out.
"""
import sys, os, re, json, argparse, subprocess, difflib, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

LAYOUTS = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'


def demangle(names):
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


def mangle_class(cls):
    parts = cls.split('::')
    if len(parts) == 1:
        return f'{len(cls)}{cls}'
    return 'N' + ''.join(f'{len(p)}{p}' for p in parts) + 'E'


def our_vtable(obj, cls):
    e = ELFFile(open(obj, 'rb'))
    sym = '_ZTV' + mangle_class(cls)
    st = e.get_section_by_name('.symtab')
    syms = list(st.iter_symbols())
    s = next((x for x in syms if x.name == sym), None)
    if s is None:
        return None
    sec = e.get_section(s['st_shndx'])
    rel = next((r for r in e.iter_sections() if isinstance(r, RelocationSection)
                and r['sh_info'] == s['st_shndx']), None)
    slots = {}
    for r in rel.iter_relocations():
        off = r['r_offset'] - s['st_value']
        if 0 <= off < s['st_size']:
            slots[off] = syms[r['r_info_sym']].name
    n = s['st_size'] // 4
    tables, cur = [], None
    for i in range(n):
        v = slots.get(i * 4)
        if v and v.startswith('_ZTI'):
            if cur is not None:
                tables.append(cur[:-1])
            cur = []
            continue
        if cur is not None:
            cur.append(v or '0')
    tables.append(cur or [])
    return tables


def short(d):
    d = re.sub(r'^non-virtual thunk to ', '', d)
    m = re.search(r'(~?\w+|operator\S+)\(.*$', d)
    return m.group(0) if m else d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('module'); ap.add_argument('cls'); ap.add_argument('obj')
    ap.add_argument('--res', nargs='*', default=[])
    ap.add_argument('--table', type=int, default=0)
    ap.add_argument('--all', action='store_true', help='print equal runs too')
    ap.add_argument('--obj-cls', help='class name in the object if it differs (namespaces)')
    a = ap.parse_args()
    rc = json.load(open(os.path.join(LAYOUTS, a.module + '.json')))['classes'][a.cls]
    raddrs = [int(x, 16) if x.startswith('0x') else 0 for x in rc['tables'][a.table]['addrs']]
    found = {}
    for p in a.res:
        for r in json.load(open(p)):
            fa = r.get('found_at') or ([r['retail']] if r['status'] == 'exact' else [])
            if len(fa) == 1:
                found.setdefault(int(fa[0], 16), r['name'])
    mp = {}
    for l in open(os.path.join(MAPS, a.module + '.lnx.map')):
        if l.startswith('0x'):
            f = l.split('\t')
            mp[int(f[0], 16)] = (f[1], float(f[3] or 0))
    rn = []
    for x in raddrs:
        if x in found:
            rn.append((found[x], 'ours'))
        elif x in mp:
            rn.append((mp[x][0], f'map{mp[x][1]:.2f}'))
        else:
            rn.append(('', ''))
    ours = our_vtable(a.obj, a.obj_cls or a.cls)
    if ours is None:
        sys.exit(f'no vtable for {a.cls} in {a.obj}')
    ot = ours[a.table] if a.table < len(ours) else []
    od = demangle(ot)
    rd = demangle([n or '?' for n, _ in rn])
    ok = [short(x) for x in od]
    rk = [short(x) if n else f'?{i}' for i, (x, (n, _)) in enumerate(zip(rd, rn))]
    print(f'{a.cls}: retail {len(raddrs)} slots, ours {len(ot)}')
    sm = difflib.SequenceMatcher(None, rk, ok, autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal' and not a.all:
            continue
        for k in range(max(i2 - i1, j2 - j1)):
            ri, oj = i1 + k, j1 + k
            r = f'[{ri}] {raddrs[ri]:#x} {rk[ri]} ({rn[ri][1]})' if ri < i2 else ''
            o = f'[{oj}] {ok[oj]}' if oj < j2 else ''
            print(f'  {tag:7} {r:70} | {o}')


if __name__ == '__main__':
    main()
