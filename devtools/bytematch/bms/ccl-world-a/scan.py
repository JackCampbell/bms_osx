#!/usr/bin/env python3
"""Find source-level differences in the lane's open functions (not layout or register choice).

usage: scan.py <metric.json> [link ...]

For each retail function the metric JSON lists as missing, takes our function of the same name
(round-3 map) from the TU's object and compares multisets of: direct-call count, virtual-call
offsets, and constants stored to outgoing argument slots (`mov dword ptr [esp + N], imm`).
Prints the functions where they differ, largest first; a constant or call that one side lacks
usually means a different argument or call in the source (e.g. NULL vs this, dynamic_cast vs IsNPC).
"""
import collections, json, os, re, sys

import lane
from lane import fm

MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3e'
HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))


def feats(code, base=0):
    c = collections.Counter()
    for ins in fm._cs_plain.disasm(code, base):
        if ins.mnemonic == 'call':
            if 'ptr' in ins.op_str:
                m = re.search(r'\+ (0x[0-9a-f]+|\d+)\]', ins.op_str)
                c['vcall ' + (hex(int(m.group(1), 0)) if m else '0x0')] += 1
            elif re.match(r'e[a-ds][xip]$', ins.op_str):
                c['vcall reg'] += 1
            else:
                c['call'] += 1
        elif ins.mnemonic == 'mov' and re.match(r'dword ptr \[esp( \+ (0x[0-9a-f]+|\d+))?\], (0x[0-9a-f]+|\d+)$',
                                                ins.op_str):
            c['arg ' + hex(int(ins.op_str.rsplit(', ', 1)[1], 0))] += 1
    return c


def main():
    d = json.load(open(sys.argv[1]))
    want = {int(x) for x in sys.argv[2:]}
    names = {}
    for l in open(MAP):
        if l.startswith('0x'):
            p = l.split('\t')
            names[int(p[0], 16)] = p[1]
    # fallback: the symbol-regex / address pairs of the it*.sh iteration scripts
    pairs = {}
    for fn in os.listdir(HERE):
        if re.match(r'it\d+\.sh$', fn):
            for rx, a in re.findall(r"'([^']+)' (0x[0-9a-f]+)", open(os.path.join(HERE, fn)).read()):
                pairs[int(a, 16)] = rx
    R = fm.load_retail(lane.RETAIL)
    tus = {t['link']: t for t in lane.lane_tus()}
    rows = []
    for r in d['rows']:
        if want and r['link'] not in want:
            continue
        t = tus[r['link']]
        obj = os.path.join(TREE, 'game/client/obj_ccl', lane.obj_name(t))
        if not os.path.exists(obj):
            continue
        ours = {f['name']: f for f in fm.obj_functions(obj)}
        for a in r['missing']:
            addr = int(a, 16)
            f = next(f for f in t['fns'] if f['addr'] == addr)
            n = names.get(addr)
            o = ours.get(n)
            if o is None and addr in pairs:
                n = next((k for k in ours if re.search(pairs[addr], k)), n)
                o = ours.get(n)
            if o is None:
                rows.append((f['size'], r['link'], addr, n or '?', None))
                continue
            fo, fr = feats(o['code']), feats(fm.retail_bytes(R, addr, f['size']), addr)
            diff = {k: fr[k] - fo[k] for k in set(fo) | set(fr) if fr[k] != fo[k]}
            rows.append((f['size'], r['link'], addr, n, (o['size'], diff)))
    for size, link, addr, n, res in sorted(rows, reverse=True):
        if res is None:
            print(f'{link:4} {addr:#x} {size:6} (no our symbol for {n[:60]})')
        elif res[1]:
            d = ' '.join(f'{k}:{v:+d}' for k, v in sorted(res[1].items()))
            print(f'{link:4} {addr:#x} {size:6} ours {res[0]:6} {n[:50]:50} retail-ours {d}')


if __name__ == '__main__':
    main()
