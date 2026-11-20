"""Linked-vs-linked effect of bytematch's GOT-relative masking (base-less `lea reg, sym@GOTOFF`).

usage: python linkpic.py <retail.so> <ours.so> [--map retail.map] [--json out] [--show N]

Pairs every retail function with ours through bytematch twice: with the modules' GOT unknown (the old
heuristics) and known (new). Prints status counts, the functions that change status, and for the first
N flips to a match the newly masked fields with both sides' GOT-relative targets and their names."""
import argparse, collections, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..'))
from bytematch import compare, loader, mapfile, x86  # noqa: E402


def nearest(mod):
    def f(va):
        n = mod.containing(va)
        return f'{compare._unlocal(n[0][0])}+{n[1]:#x}' if n else None
    return f


def run(retail, ours, got):
    for m in (retail, ours):
        m.got = got[m]
    res, _ = compare.pair_all(retail.functions, compare.dedupe_ours(ours.functions))
    return {r.key: r for r in res if r.ours is not None}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('retail')
    ap.add_argument('ours')
    ap.add_argument('--map', action='append', default=[])
    ap.add_argument('--json')
    ap.add_argument('--show', type=int, default=6)
    a = ap.parse_args()
    R = loader.load_one(a.retail)
    for m in a.map:
        mapfile.apply_map(R, m)
    O = loader.load_one(a.ours)
    got = {R: R.got, O: O.got}
    before = run(R, O, {R: None, O: None})
    after = run(R, O, got)
    ok = (compare.EXACT, compare.MASKED)
    cb = collections.Counter(r.status for r in before.values())
    ca = collections.Counter(r.status for r in after.values())
    flips = [k for k in after if before[k].status not in ok and after[k].status in ok]
    lost = [k for k in after if before[k].status in ok and after[k].status not in ok]
    print(f'GOT retail {R.got:#x} ours {O.got:#x}; paired {len(after)}')
    print('before', dict(cb))
    print('after ', dict(ca))
    print(f'flipped to match: {len(flips)}; lost: {len(lost)}')
    for k in lost[:10]:
        print('  lost', k, after[k].reason)
    rows = []
    rnear, onear = nearest(R), nearest(O)
    for k in flips:
        r = after[k]
        rt, ot = {}, {}
        x86.address_fields(r.retail.data, r.retail.addr, None, compare._got(R), rt)
        x86.address_fields(r.ours.data, r.ours.addr, None, compare._got(O), ot)
        R.got = O.got = None
        bm, _ = compare.build_mask(r.retail, r.ours, r.retail.data, r.ours.data)
        R.got, O.got = got[R], got[O]
        am, _ = compare.build_mask(r.retail, r.ours, r.retail.data, r.ours.data)
        new = sorted(o for o in am - bm if o in rt or o in ot)
        fields = []
        for off in new:
            rv, ov = rt.get(off), ot.get(off)
            fields.append(dict(off=off, retail=hex(rv) if rv else None, ours=hex(ov) if ov else None,
                               rname=rnear(rv) if rv else None, oname=onear(ov) if ov else None))
        rows.append(dict(key=k, size=r.retail.size, before=before[k].reason, fields=fields))
    for x in rows:
        fs = x['fields']
        x['verdict'] = ('same' if fs and all(f['rname'] and f['rname'] == f['oname'] for f in fs) else
                        'differ' if any(f['rname'] and f['oname'] and f['rname'] != f['oname'] for f in fs) else 'unresolved')
    v = collections.Counter(x['verdict'] for x in rows)
    print(f'flips by new-field targets (containing symbol + offset, both sides): {dict(v)}')
    for x in rows:
        if x['verdict'] == 'differ':
            print('  DIFFER', x['key'], [f for f in x['fields'] if f['rname'] != f['oname']][:2])
    for x in rows[:a.show]:
        print(' ', x['key'], x['size'], x['before'])
        for f in x['fields']:
            print('     ', f)
    if a.json:
        json.dump(dict(before=dict(cb), after=dict(ca), flips=rows, lost=[(k, after[k].reason) for k in lost]), open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
