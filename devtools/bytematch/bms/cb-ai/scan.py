#!/usr/bin/env python3
"""Source-level differences in the lane's non-exact functions (ccl-world-a's scan.py for this lane).

usage: scan.py [tu-substr ...] [--min N]
For every non-exact retail function of the selected TUs, compares multisets of: direct-call count,
virtual-call offsets, and constants stored to outgoing argument slots (`mov dword ptr [esp+N], imm`),
plus the size ratio. Prints the functions where they differ, largest first. A call or constant that
one side lacks usually means a different call or argument in the source, not layout.
"""
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cb  # noqa: E402


def feats(code, base=0):
    import fnmatch_named as fm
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
    import fnmatch_named as fm
    a = sys.argv[1:]
    mn = 0
    if '--min' in a:
        i = a.index('--min')
        mn = int(a[i + 1])
        a = a[:i] + a[i + 2:]
    R = fm.load_retail(cb.RETAIL)
    mt = cb.manifest_tus()
    allf = cb.all_functions()
    rows = []
    for f in cb.select(a):
        ours = {fn['name']: fn for fn in (cb.our_functions(f) or [])}
        for m in mt[f]:
            if m['size'] < mn:
                continue
            o = ours.get(m['name']) or allf.get(m['name'])
            if o is None:
                rows.append((m['size'], f, m, None))
                continue
            rb = fm.retail_bytes(R, m['srv'], m['size'])
            if o['size'] == m['size'] and fm.masked_eq(rb, o['code'], o['mask']):
                continue
            fo, fr = feats(o['code']), feats(rb, m['srv'])
            d = {k: fr[k] - fo[k] for k in set(fo) | set(fr) if fr[k] != fo[k]}
            rows.append((m['size'], f, m, (o['size'], d)))
    for size, f, m, res in sorted(rows, key=lambda r: -r[0]):
        tu = os.path.basename(f)
        if res is None:
            print(f"{tu:28} {size:6} (none) {m['dem'][:70]}")
        elif res[1]:
            d = ' '.join(f'{k}:{v:+d}' for k, v in sorted(res[1].items()))
            print(f"{tu:28} {size:6} ours {res[0]:6} {m['dem'][:60]:60} retail-ours {d}")


if __name__ == '__main__':
    main()
