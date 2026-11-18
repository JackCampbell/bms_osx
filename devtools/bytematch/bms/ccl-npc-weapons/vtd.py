#!/usr/bin/env python3
"""Retail client vtable of a class next to its base: overridden and new slots, with the names
of the base's slot (layouts lane extraction + map), sizeof of both.

usage: vtd.py CLASS [BASE]     (BASE defaults to the typeinfo base)
"""
import json, os, sys

VT = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'


def main():
    c = json.load(open(VT))['classes']
    cls = sys.argv[1]
    k = c[cls]
    base = sys.argv[2] if len(sys.argv) > 2 else (k['bases'][0][0] if k.get('bases') else None)
    b = c.get(base, {})
    sizes = json.load(open(VT.replace('.json', '.sizes.json')))
    sz = lambda n: (sizes.get(n) or {}).get('size') if isinstance(sizes.get(n), dict) else sizes.get(n)
    print(f"{cls} sizeof {sz(cls)} bases {k.get('bases')} | {base} sizeof {sz(base)}")
    ours = []
    oc = '/Volumes/Storage/sco/bms-survey/ccl-npc-weapons-scratch/objvt.json'
    if base and os.path.exists(oc):
        import subprocess
        v = json.load(open(oc)).get('_ZTV%d%s' % (len(base), base), [])
        ours = subprocess.run(['c++filt'], input='\n'.join(v), capture_output=True, text=True).stdout.split('\n')[:len(v)]
    # our vtable group is one flat array: 2 header words per table
    pos = 0
    for ti, t in enumerate(k['tables']):
        bt = b['tables'][ti] if b and ti < len(b.get('tables', [])) else {'addrs': [], 'slots': []}
        print(f"-- table {ti} offset_to_top {t['offset_to_top']} slots {len(t['addrs'])} (base {len(bt['addrs'])})")
        for i, (a, s) in enumerate(zip(t['addrs'], t['slots'])):
            ba = bt['addrs'][i] if i < len(bt['addrs']) else None
            on = ours[pos + 2 + i] if pos + 2 + i < len(ours) else ''
            if a != ba or '--all' in sys.argv:
                bs = bt['slots'][i] if i < len(bt['slots']) else 'NEW'
                print(f"  {i:4} {i*4:#6x} {a:10} {s:28.28} | base: {bs:24.24} | ours: {on}")
        pos += 2 + len(bt['addrs'])


if __name__ == '__main__':
    main()
