#!/usr/bin/env python3
"""Find source-level differences in the lane's open functions (not layout or register choice).

usage: scan.py [--obj DIR] <tu basename|all> [...]

Server version of bms-ccl-world-a-r2's ccl-world-a/scan.py. For every non-exact retail function
of the TUs, compares multisets of: direct-call count, virtual-call offsets, and constants stored
to outgoing argument slots (`mov dword ptr [esp + N], imm`) between our object and server_srv.so.
Prints the functions where they differ, largest first; a constant or call one side lacks usually
means a different argument or call in the source.
"""
import argparse, collections, json, os, re

import tumatch
from fnmatch_named import _cs_plain, load_retail, obj_functions, retail_bytes


def feats(code, base=0):
    c = collections.Counter()
    for ins in _cs_plain.disasm(code, base):
        if ins.mnemonic == 'call':
            if 'ptr' in ins.op_str:
                m = re.search(r'\+ (0x[0-9a-f]+|\d+)\]', ins.op_str)
                c['vcall ' + (hex(int(m.group(1), 0)) if m else '0x0')] += 1
            elif re.match(r'e[a-ds][xip]$', ins.op_str):
                c['vcall reg'] += 1
            else:
                c['call'] += 1
        elif ins.mnemonic == 'mov' and re.match(r'(dword|word|byte) ptr \[esp( \+ (0x[0-9a-f]+|\d+))?\], '
                                                r'(0x[0-9a-f]+|\d+)$', ins.op_str):
            c['arg ' + hex(int(ins.op_str.rsplit(', ', 1)[1], 0))] += 1
    return c


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(tumatch.TREE, 'game/server/obj_' + os.environ.get('VAR', 'cbw')))
    ap.add_argument('-a', action='store_true', help='also print functions with no difference')
    ap.add_argument('tus', nargs='+')
    a = ap.parse_args()
    m = json.load(open(tumatch.MANIFEST))
    F = m['function_fields']
    by = tumatch.corrected_tus(m)
    files = tumatch.lane_files('kept')
    want = []
    for t in a.tus:
        want += files if t == 'all' else [f for f in tumatch.lane_files() if os.path.basename(f) in (t, t + '.cpp')]
    R = load_retail(tumatch.SO)
    rows = []
    for f in want:
        o = os.path.join(a.obj, os.path.basename(f)[:-4] + '.o')
        if not os.path.exists(o):
            continue
        ours = {}
        for fn in obj_functions(o):
            ours.setdefault(fn['name'], fn)
        for rec in by[f]['functions']:
            r = dict(zip(F, rec))
            fn = ours.get(r['name'])
            if fn is None:
                continue
            rb = retail_bytes(R, r['srv'], r['size'])
            if fn['size'] == r['size'] and tumatch.masked_eq(rb, fn['code'], fn['mask']):
                continue
            fo, fr = feats(fn['code']), feats(rb, r['srv'])
            diff = {k: fr[k] - fo[k] for k in set(fo) | set(fr) if fr[k] != fo[k]}
            if diff or a.a:
                rows.append((r['size'], os.path.basename(f), fn['size'], r['dem'], diff))
    for size, tu, osz, dem, diff in sorted(rows, reverse=True):
        d = ' '.join(f'{k}:{v:+d}' for k, v in sorted(diff.items()))
        print(f'{tu[:24]:24} {size:6} ours {osz:6} {dem[:60]:60} retail-ours {d}')


if __name__ == '__main__':
    main()
