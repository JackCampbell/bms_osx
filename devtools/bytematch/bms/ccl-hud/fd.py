#!/usr/bin/env python3
"""Pair compiled functions of an object with retail client.so addresses and diff them.

usage: fd.py <obj.o>                      every own function: pairing source, status, class of diff
       fd.py <obj.o> <symbol-regex> [N]   side-by-side disassembly of matching paired functions
       fd.py <obj.o> <symbol-regex> 0xADDR [N]   force the retail address

Pairing, first hit wins: pairs.txt next to this script ("<mangled or demangled name> 0xADDR",
'#' comments), our vtables (_ZTV relocations) against the RTTI vtables of the layouts lane
(same class name and offset_to_top), then high-confidence client map names. A function is exact
when its relocation-masked bytes equal retail at the paired address; otherwise "found" tells
whether it is exact anywhere else in retail .text.
"""
import collections, itertools, json, os, re, subprocess, sys

import capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'client'))
from fnmatch_client import load_retail, load_map, obj_functions, retail_bytes, masked_eq, find_all, classify  # noqa: E402

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3e'
RTTI = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def demangle(xs):
    p = subprocess.run(['c++filt'], input='\n'.join(xs), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(xs)]


def our_vtables(path):
    """{class: [(offset_to_top, [symbol or None per slot])]} from _ZTV symbols."""
    out = {}
    with open(path, 'rb') as f:
        e = ELFFile(f)
        st = e.get_section_by_name('.symtab')
        secs = list(e.iter_sections())
        rel = collections.defaultdict(dict)
        for s in secs:
            if isinstance(s, RelocationSection):
                sym = e.get_section(s['sh_link'])
                for r in s.iter_relocations():
                    rel[s['sh_info']][r['r_offset']] = sym.get_symbol(r['r_info_sym']).name
        vts = [s for s in st.iter_symbols() if s.name.startswith('_ZTV') and s['st_size']]
        names = demangle([s.name for s in vts])
        for s, dn in zip(vts, names):
            cls = dn.replace('vtable for ', '')
            idx = s['st_shndx']
            data = secs[idx].data()
            base, n = s['st_value'], s['st_size'] // 4
            tables, cur = [], None
            i = 0
            while i < n:
                off = base + 4 * i
                r = rel[idx].get(off)
                word = int.from_bytes(data[off:off + 4], 'little', signed=True)
                if r is None and i + 1 < n and (rel[idx].get(off + 4, '').startswith('_ZTI')):
                    cur = (word, [])
                    tables.append(cur)
                    i += 2
                    continue
                if cur is not None:
                    cur[1].append(r)
                i += 1
            out[cls] = tables
    return out


def pairs_for(path, R, rtti):
    pairs = {}
    pf = os.path.join(HERE, 'pairs.txt')
    manual = {}
    if os.path.exists(pf):
        for line in open(pf):
            line = line.split('#')[0].strip()
            if line:
                name, addr = line.rsplit(None, 1)
                manual[name] = int(addr, 16)
    fns = obj_functions(path)
    dn = dict(zip([f['name'] for f in fns], demangle([f['name'] for f in fns])))
    clone = lambda s: re.sub(r'\.(part|isra|constprop)\.\d+', r'.\1', s)
    manual.update({clone(k): v for k, v in list(manual.items())})
    for f in fns:
        n = f['name']
        for k in (n, dn[n], clone(n)):
            if k in manual:
                pairs[n] = (manual[k], 'manual')
                break
    for cls, tables in our_vtables(path).items():
        rc = rtti.get(cls)
        if not rc:
            continue
        for ott, syms in tables:
            rt = [t for t in rc['tables'] if t['offset_to_top'] == ott]
            if not rt:
                continue
            for si, s in enumerate(syms):
                if s and si < len(rt[0]['addrs']) and rt[0]['addrs'][si].startswith('0x'):
                    pairs.setdefault(s, (int(rt[0]['addrs'][si], 16), f'vt {cls}[{ott}:{si}]'))
    for f in fns:
        for a, sz in R['names'].get(f['name'], []):
            if R['conf'][(a, sz)] >= 0.6:
                pairs.setdefault(f['name'], (a, 'map'))
    return fns, dn, pairs


def main():
    R = load_retail(RETAIL)
    load_map(R, MAP, 0.0)
    rtti = json.load(open(RTTI))['classes']
    path = sys.argv[1]
    fns, dn, pairs = pairs_for(path, R, rtti)
    if len(sys.argv) == 2:
        c = collections.Counter()
        for f in fns:
            if f['section'].startswith('.text.startup'):
                continue
            p = pairs.get(f['name'])
            st = ''
            if p:
                rb = retail_bytes(R, p[0], f['size'])
                ok = rb is not None and masked_eq(rb, f['code'], f['mask'])
                if ok:
                    st = 'exact'
                else:
                    st = 'DIFF ' + classify(f['code'], retail_bytes(R, p[0], max(f['size'], 1)) or b'')
            hits = find_all(R['text'], f['code'], f['mask'], limit=1) if st != 'exact' else [1]
            fd = 'found' if hits else ''
            c[st.split()[0] if st else 'unpaired'] += 1
            c['found'] += bool(hits)
            where = f"0x{p[0]:06x} {p[1][:28]:28}" if p else ' ' * 37
            print(f"{f['size']:6} {where} {st:18} {fd:5} {dn[f['name']][:90]}")
        print(dict(c))
        return
    pat = re.compile(sys.argv[2])
    force = int(sys.argv[3], 16) if len(sys.argv) > 3 and sys.argv[3].startswith('0x') else None
    lim = int(sys.argv[-1]) if len(sys.argv) > 3 and not sys.argv[-1].startswith('0x') else 120
    for f in fns:
        if not (pat.search(f['name']) or pat.search(dn[f['name']])):
            continue
        a = force or (pairs.get(f['name']) or (None,))[0]
        if a is None:
            print(f"== {dn[f['name']]}: no pairing")
            continue
        sizes = [sz for (aa, sz) in [v for lst in R['names'].values() for v in lst] if aa == a] if False else []
        rb = retail_bytes(R, a, max(f['size'], 64) + 256)
        da = [f"{i.mnemonic} {i.op_str}" for i in cs.disasm(f['code'], 0)]
        db = []
        for i in cs.disasm(rb, 0):
            db.append(f"{i.mnemonic} {i.op_str}")
            if len(db) >= len(da) + 8:
                break
        print(f"== {dn[f['name']]} ours={f['size']} retail@0x{a:x}")
        for x, y in itertools.islice(itertools.zip_longest(da, db, fillvalue=''), lim):
            print(f"{'  ' if x == y else '* '}{x:56.56} | {y}")


if __name__ == '__main__':
    main()
