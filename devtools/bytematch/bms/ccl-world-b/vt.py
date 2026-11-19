#!/usr/bin/env python3
"""Print a retail client.so vtable with the slots the class overrides relative to its base.

usage: vt.py [-a] <class> [table index]
Each slot: index, byte offset, address, client map name (confidence), and '*' when the address
differs from the primary base's slot (an override or a new virtual). -a prints every slot, not
only the changed ones. Retail tables come from the layouts lane (layouts-scratch/retail/client.json).
"""
import json
import sys

LAY = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map'


def main():
    args = sys.argv[1:]
    allslots = '-a' in args
    args = [a for a in args if a != '-a']
    cls = args[0]
    ti = int(args[1]) if len(args) > 1 else 0
    C = json.load(open(LAY))['classes']
    names = {}
    for line in open(MAP):
        f = line.rstrip('\n').split('\t')
        if len(f) > 3 and not line.startswith('#'):
            names[int(f[0], 16)] = (f[1], float(f[3] or 1))
    c = C[cls]
    print(cls, 'size', c.get('size'), 'bases', c.get('bases'), 'tables', len(c['tables']))
    t = c['tables'][ti]
    base = None
    if c.get('bases'):
        b = C.get(c['bases'][0][0])
        if b and len(b['tables']) > ti:
            base = b['tables'][ti]['addrs']
    print('table', ti, 'offset_to_top', t.get('offset_to_top'), 'slots', len(t['addrs']))
    for i, a in enumerate(t['addrs']):
        changed = base is None or i >= len(base) or base[i] != a
        if not (allslots or changed):
            continue
        n = names.get(int(a, 16))
        nm = f"{n[0]} ({n[1]:.2f})" if n else ''
        print(f"{'*' if changed else ' '} {i:4} +{4 * i:#05x} {a:>9} {nm}")


if __name__ == '__main__':
    main()
