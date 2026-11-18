#!/usr/bin/env python3
"""Retail client.so vtable of a class, slot by slot, named through the base class.

usage: vt.py [--objs DIR] [--all] <class>

For every slot of each table (primary and secondary) prints the retail address, whether the
class overrides the base class's slot (address differs from the base's retail table) or adds it,
the name our compiled base vtable has at that slot (objects in --objs, default the client lane's
r6 build), the client map name of the retail function, and '*' when the function lies in one of
this lane's TUs. Without --all only overridden/new slots are shown.
"""
import argparse, csv, glob, json, os, subprocess, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lane  # noqa: E402

RETAIL_JSON = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'
CSV = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.csv'
OBJS = '/Users/yashsingh/.t3/worktrees/source-engine/t3-d30b64f1-24ed7222c403e400/game/client/obj_r6'


def mangle_ztv(cls):
    parts = cls.split('::')
    if len(parts) == 1:
        return '_ZTV%d%s' % (len(cls), cls)
    return '_ZTVN' + ''.join('%d%s' % (len(p), p) for p in parts) + 'E'


def our_vtable(objdir, cls):
    sym = mangle_ztv(cls)
    for o in sorted(glob.glob(os.path.join(objdir, '*.o'))):
        try:
            out = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-nm', '--defined-only', o],
                                 capture_output=True, text=True).stdout
        except Exception:
            continue
        if (' V %s\n' % sym) not in out and (' R %s\n' % sym) not in out and (' D %s\n' % sym) not in out:
            continue
        e = ELFFile(open(o, 'rb'))
        st = e.get_section_by_name('.symtab')
        s = next(s for s in st.iter_symbols() if s.name == sym)
        sec = e.get_section(s['st_shndx'])
        slots = {}
        for rs in e.iter_sections():
            if isinstance(rs, RelocationSection) and rs['sh_info'] == s['st_shndx']:
                syms = e.get_section(rs['sh_link'])
                for r in rs.iter_relocations():
                    off = r['r_offset'] - s['st_value']
                    if 0 <= off < s['st_size']:
                        slots[off // 4] = syms.get_symbol(r['r_info_sym']).name
        n = s['st_size'] // 4
        ents = [slots.get(i, '0') for i in range(n)]
        dem = subprocess.run(['c++filt'], input='\n'.join(ents), capture_output=True, text=True).stdout.split('\n')
        # split into tables at offset-to-top/typeinfo pairs
        tables, cur = [], None
        for i in range(n):
            if ents[i].startswith('_ZTI'):
                cur = []
                tables.append(cur)
            elif cur is not None and not (i + 1 < n and ents[i + 1].startswith('_ZTI')):
                cur.append(dem[i])
        return os.path.basename(o), tables
    return None, []


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--objs', default=OBJS)
    ap.add_argument('--all', action='store_true')
    ap.add_argument('cls')
    a = ap.parse_args()
    d = json.load(open(RETAIL_JSON))['classes']
    names = {int(r['address'], 16): (r['demangled'], r['confidence']) for r in csv.DictReader(open(CSV))}
    mine = {f['addr'] for t in lane.lane_tus() for f in t['fns']}
    c = d[a.cls]
    print(f"{a.cls}: size {c.get('size')} bases {c.get('bases')} vtable {c.get('vtable')}")
    base = c['bases'][0][0] if c.get('bases') else None
    btabs = d[base]['tables'] if base in d else []
    obj, ours = our_vtable(a.objs, base) if base else (None, [])
    if base:
        print(f"base {base}: our vtable from {obj}, tables {[len(t) for t in ours]}, retail {[len(t['addrs']) for t in btabs]}")
    for ti, t in enumerate(c['tables']):
        bt = btabs[ti]['addrs'] if ti < len(btabs) else []
        on = ours[ti] if ti < len(ours) else []
        print(f"-- table {ti} offset_to_top {t['offset_to_top']} ({len(t['addrs'])} slots)")
        for i, ad in enumerate(t['addrs']):
            a_ = int(ad, 16)
            st = 'new' if i >= len(bt) else ('inh' if bt[i] == ad else 'OVR')
            if st == 'inh' and not a.all:
                continue
            nm, cf = names.get(a_, ('', ''))
            print(f"  {i:3} {ad:>9} {st} {'*' if a_ in mine else ' '} {on[i] if i < len(on) else '':60.60} | {nm} [{cf}]")


if __name__ == '__main__':
    main()
