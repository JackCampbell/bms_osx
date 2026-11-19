#!/usr/bin/env python3
"""Source-difference scan and stub check over the lane's open functions (server port of
bms-ccl-world-a-r2's ccl-world-a/scan.py).

usage: scan.py [--lane mine|world|npc|all] [--stubs RATIO] [--all-diffs] <tu|all> [...]

For every retail function tumatch.py pairs with ours and finds not exact, compares multisets of
direct-call count, virtual-call offsets and constants stored to outgoing argument slots
(`mov dword ptr [esp + N], imm`). A constant or call one side lacks usually means a different
argument or call in the source. With --stubs, lists instead the functions whose size is below
RATIO times retail's (default 0.6) plus the missing ones.
"""
import argparse, collections, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tumatch  # noqa: E402
from tumatch import json, load_retail, obj_functions, retail_bytes, masked_eq, clone_partner  # noqa: E402
import fnmatch_named as fm  # noqa: E402

ARG = re.compile(r'dword ptr \[esp( \+ (0x[0-9a-f]+|\d+))?\], (0x[0-9a-f]+|\d+)$')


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
        elif ins.mnemonic == 'mov' and ARG.match(ins.op_str):
            c['arg ' + hex(int(ins.op_str.rsplit(', ', 1)[1], 0))] += 1
    return c


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(tumatch.TREE, 'game/server/obj_' + os.environ.get('VAR', 'cbw2')))
    ap.add_argument('--lane', default='mine')
    ap.add_argument('--stubs', type=float, nargs='?', const=0.6)
    ap.add_argument('tus', nargs='+')
    a = ap.parse_args()
    m = json.load(open(tumatch.MANIFEST))
    F = m['function_fields']
    by = tumatch.corrected_tus(m)
    want = []
    for t in a.tus:
        if t == 'all':
            want += tumatch.lane_files(a.lane)
        else:
            want += [f for f in tumatch.lane_files('all') if f == t or os.path.basename(f) in (t, t + '.cpp')]
    R = load_retail(tumatch.SO)
    rows = []
    for f in want:
        o = os.path.join(a.obj, os.path.basename(f)[:-4] + '.o')
        ours = {}
        if os.path.exists(o):
            for fn in obj_functions(o):
                ours.setdefault(fn['name'], fn)
        recs = [dict(zip(F, rec)) for rec in by[f]['functions']]
        names = {r['name'] for r in recs}
        for r in recs:
            fn = ours.get(r['name']) or clone_partner(r['name'], ours, names)
            rb = retail_bytes(R, r['srv'], r['size'])
            tu = os.path.basename(f)[:-4]
            if fn is None:
                rows.append((r['size'], tu, r['dem'], None, 'missing'))
                continue
            if fn['size'] == r['size'] and masked_eq(rb, fn['code'], fn['mask']):
                continue
            if a.stubs is not None:
                if fn['size'] < a.stubs * r['size']:
                    rows.append((r['size'], tu, r['dem'], fn['size'], 'small'))
                continue
            fo, fr = feats(fn['code']), feats(rb, r['srv'])
            d = {k: fr[k] - fo[k] for k in set(fo) | set(fr) if fr[k] != fo[k]}
            if d:
                rows.append((r['size'], tu, r['dem'], fn['size'], ' '.join(f'{k}:{v:+d}' for k, v in sorted(d.items()))))
    for size, tu, dem, osz, note in sorted(rows, key=lambda x: -x[0]):
        print(f'{tu[:24]:24} {size:6} ours {osz if osz is not None else "-":>6}  {dem[:70]:70} {note}')


if __name__ == '__main__':
    main()
