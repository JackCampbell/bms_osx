#!/usr/bin/env python3
"""String-constant diff for the cb-weapons lane TUs (bms-render-r2's idea, bms-server-r2's strdiff_srv.py
reading of retail code), per function and in both directions.

usage: strdiff.py [--obj DIR] [--lane all|kept|released] [--min N] <tu|all> [...]

Retail: strings each retail function of the TU reads through a GOT-relative displacement (tumatch.py's
corrected TU boundaries; float/SSE operands skipped). Ours: string literals our function of the same name
reads (GOTOFF into a mergeable string section). For each paired function prints strings only retail reads
(`-`) and only ours reads (`+`); for retail functions we don't compile, their strings (`-`, marked
missing). A retail-only string our object carries elsewhere in the TU is marked `(elsewhere)`: the code
reading it sits in another function of ours (inlining or a moved block), not unwritten.
"""
import argparse, json, os, re, sys

import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '../server'))
import tumatch  # noqa: E402
from fnmatch_named import obj_functions  # noqa: E402
from rdis import Image  # noqa: E402

PR = set(range(32, 127)) | {9, 10, 13}
RX = re.compile(r'\[e[a-z]{2} ([+-]) (0x[0-9a-f]+)\]')


def printable(s, n):
    return len(s) >= n and all(c in PR for c in s)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(tumatch.TREE, 'game/server/obj_cbw'))
    ap.add_argument('--lane', choices=('all', 'kept', 'released'), default='kept')
    ap.add_argument('--min', type=int, default=3)
    ap.add_argument('--json')
    ap.add_argument('tus', nargs='+')
    a = ap.parse_args()

    m = json.load(open(tumatch.MANIFEST))
    F = m['function_fields']
    by = tumatch.corrected_tus(m)
    want = []
    for t in a.tus:
        want += tumatch.lane_files(a.lane) if t == 'all' else \
            [f for f in tumatch.lane_files() if f == t or os.path.basename(f) in (t, t + '.cpp')]

    img = Image(tumatch.SO)
    ro_base, ro = img.data['.rodata']
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def retail_strings(addr, size):
        out = set()
        code = img.bytes_at(addr, size)
        for i in cs.disasm(code or b'', addr):
            mn = i.mnemonic
            if mn.startswith(('f', 'cvt')) or mn.endswith(('ss', 'sd', 'ps', 'pd')):
                continue
            for mm in RX.finditer(i.op_str):
                t = (img.got + int(mm.group(2), 16) * (1 if mm.group(1) == '+' else -1)) & 0xffffffff
                o = t - ro_base
                if 0 <= o < len(ro):
                    s = ro[o:ro.find(b'\0', o)]
                    if printable(s, a.min):
                        out.add(s)
        return out

    report, totals = {}, [0, 0, 0]
    for f in want:
        o = os.path.join(a.obj, os.path.basename(f)[:-4] + '.o')
        ours = {}
        if os.path.exists(o):
            for fn in obj_functions(o, refs=True):
                ours.setdefault(fn['name'], fn)
        carried = set()
        for fn in ours.values():
            for _, (c, is_str) in fn['literals']:
                if is_str:
                    s = c.rstrip(b'\0')
                    carried.update(s[k:] for k in range(len(s)))
        recs = [dict(zip(F, rec)) for rec in by[f]['functions']]
        names = {r['name'] for r in recs}
        rows = []
        for r in recs:
            rs = retail_strings(r['srv'], r['size'])
            fn = ours.get(r['name']) or tumatch.clone_partner(r['name'], ours, names)
            if fn is None:
                if rs:
                    rows.append((r['dem'], 'missing', sorted(rs), []))
                continue
            os_ = {c.rstrip(b'\0') for _, (c, is_str) in fn['literals'] if is_str}
            os_ = {s for s in os_ if printable(s, a.min)}
            minus = sorted(rs - os_)
            plus = sorted(os_ - rs)
            if minus or plus:
                rows.append((r['dem'], 'paired', minus, plus))
        if not rows:
            continue
        print(f'== {f}')
        out = []
        for dem, kind, minus, plus in rows:
            print(f'  {dem[:110]}' + (' [missing]' if kind == 'missing' else ''))
            for s in minus:
                tag = ' (elsewhere)' if kind == 'paired' and s in carried else ''
                print(f'    - {s.decode("latin-1")[:110]!r}{tag}')
                totals[0 if not tag else 2] += 1
            for s in plus:
                print(f'    + {s.decode("latin-1")[:110]!r}')
                totals[1] += 1
            out.append(dict(function=dem, kind=kind, retail_only=[s.decode('latin-1') for s in minus],
                            ours_only=[s.decode('latin-1') for s in plus]))
        report[f] = out
    print(f'total: {totals[0]} retail-only, {totals[2]} retail-only but carried elsewhere in the TU, '
          f'{totals[1]} ours-only strings', file=sys.stderr)
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
