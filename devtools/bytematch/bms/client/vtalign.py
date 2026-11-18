#!/usr/bin/env python3
"""Align a retail client.so vtable with the same class's vtable in compiled objects.

usage: vtalign.py <class> <obj.o|dir> [...]

Retail slot addresses come from the layouts lane's extraction
(layouts-scratch/retail/client.json). Our vtable is read from the object that defines
_ZTV<class> (one R_386_32 relocation per slot). A slot pair scores by code: masked bytes equal
(1.0), same mnemonic sequence (0.9), similar mnemonics (0.8 x ratio), or by name when the
client map names the retail function with confidence >= 0.9. A monotone alignment then shows
inserted retail slots (Crowbar virtuals), removed source slots and renamed ones.
"""
import collections, difflib, json, os, struct, subprocess, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from client_tus import Retail, DEPOT, MAP, align, mnems
from fnmatch_client import obj_functions, iter_objs, masked_eq

LAY = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'


def mangle_cls(c):
    parts = c.split('::')
    if len(parts) == 1:
        return f'{len(c)}{c}'
    return 'N' + ''.join(f'{len(p)}{p}' for p in parts) + 'E'


def our_vtable(objs, cls):
    sym = '_ZTV' + mangle_cls(cls)
    for o in objs:
        with open(o, 'rb') as f:
            e = ELFFile(f)
            st = e.get_section_by_name('.symtab')
            hit = [s for s in st.iter_symbols() if s.name == sym and s['st_size']]
            if not hit:
                continue
            s = hit[0]
            secs = list(e.iter_sections())
            syms = list(st.iter_symbols())
            sec = s['st_shndx']
            rel = {}
            for rs in e.iter_sections():
                if isinstance(rs, RelocationSection) and rs['sh_info'] == sec:
                    for r in rs.iter_relocations():
                        rel[r['r_offset']] = syms[r['r_info_sym']].name
            start, size = s['st_value'], s['st_size']
            tables, cur = [], None
            data = secs[sec].data()
            off = start
            while off < start + size:
                name = rel.get(off)
                val = struct.unpack_from('<i', data, off)[0]
                if name is None and (off + 4 < start + size and rel.get(off + 4, '').startswith('_ZTI')):
                    cur = dict(offset_to_top=val, slots=[])
                    tables.append(cur)
                    off += 8
                    continue
                if cur is not None:
                    cur['slots'].append(name)
                off += 4
            return o, tables
    return None, []


def demangle(names):
    names = [n or '' for n in names]
    out = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names),
                         capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


def main():
    cls = sys.argv[1]
    objs = list(iter_objs(sys.argv[2:]))
    R = Retail(DEPOT)
    import csv
    fmap = {int(r['address'], 16): r for r in csv.DictReader(open(MAP.replace('.map', '.csv')))}
    code = {}
    for o in objs:
        try:
            for fn in obj_functions(o):
                code.setdefault(fn['name'], fn)
        except Exception:
            pass
    rv = json.load(open(LAY))['classes'][cls]
    where, ours = our_vtable(objs, cls)
    print(f'== {cls}: ours from {where}')
    D = demangle([n for t in ours for n in t['slots']] +
                 [fmap.get(int(a, 16), {}).get('name') for t in rv['tables'] for a in t['addrs'] if a])
    for ti, rt in enumerate(rv['tables']):
        ot = ours[ti]['slots'] if ti < len(ours) else []
        raddr = [int(a, 16) if a else None for a in rt['addrs']]
        rmn = {}

        def score(i, j):
            a, n = raddr[i], ot[j]
            if a is None or n is None:
                return 0.0
            f = code.get(n)
            r = fmap.get(a)
            if f:
                size = int(r['size']) if r else f['size']
                rb = R.code(a, size)
                if size == f['size'] and masked_eq(rb, f['code'], f['mask']):
                    return 1.0
                if a not in rmn:
                    rmn[a] = mnems(rb)
                x, y = rmn[a], mnems(f['code'])
                if x == y:
                    return 0.9
                if min(len(x), len(y)) >= 0.6 * max(len(x), len(y)):
                    q = difflib.SequenceMatcher(None, x, y, autojunk=False).ratio()
                    if q >= 0.75:
                        return 0.8 * q
            if r and r['name'] == n and float(r['confidence'] or 0) >= 0.9:
                return 0.9
            return 0.0
        pairs = align(raddr, ot, score, 0.55)
        print(f"-- table {ti} offset_to_top {rt['offset_to_top']}: retail {len(raddr)} ours {len(ot)}, "
              f'{len(pairs)} paired')
        pi = {i: (j, s) for i, j, s in pairs}
        pj = {j for _, j, _ in pairs}
        j_next = 0
        for i, a in enumerate(raddr):
            if i in pi:
                j, s = pi[i]
                for jj in range(j_next, j):
                    if jj not in pj:
                        print(f'      {"":>10}  (source only)  [{jj}] {D.get(ot[jj], ot[jj])}')
                j_next = j + 1
                print(f'  {i:3d} {a:#9x}  {s:.2f}  [{j}] {D.get(ot[j], ot[j])}')
            else:
                r = fmap.get(a, {}) if a else {}
                nm = D.get(r.get('name'), '') if r.get('name') else ''
                print(f'  {i:3d} {a or 0:#9x}   --   ?   size {r.get("size", "?")} {nm} [{r.get("confidence", "")}]')
        for jj in range(j_next, len(ot)):
            if jj not in pj:
                print(f'      {"":>10}  (source only)  [{jj}] {D.get(ot[jj], ot[jj])}')


if __name__ == '__main__':
    main()
