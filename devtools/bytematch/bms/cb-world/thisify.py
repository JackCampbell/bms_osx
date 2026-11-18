#!/usr/bin/env python3
"""Name `this` member accesses in annotated Ghidra output (decomp.sh + annotate.py).

usage: thisify.py <base offsets.txt> [--derived conf.txt] <in.c> > out.c
In every function, param_1 is taken as `this`: param_1[N] (int* typed), *(T *)(param_1 + N) and
*(T *)((int)param_1 + 0xNN) become this->member or this->member+delta (byte offsets).
The base table ("0xOFF name" lines, from memberoffs.py) names offsets below the first derived
offset. The optional derived table ("0xOFF name size" lines, retail-confirmed members) names
offsets inside a listed member; any other derived offset prints as f_XXXX.
"""
import bisect
import re
import sys


def load(path):
    rows = []
    for l in open(path):
        p = l.split()
        rows.append((int(p[0], 16), p[1], int(p[2], 0) if len(p) > 2 else None))
    rows.sort()
    return rows


def main():
    args = sys.argv[1:]
    base = load(args.pop(0))
    derived = []
    if args[0] == '--derived':
        args.pop(0)
        derived = load(args.pop(0))
    lo = derived[0][0] if derived else 1 << 30
    bkeys = [o for o, _, _ in base]
    dkeys = [o for o, _, _ in derived]

    def name(off):
        if off >= lo:
            i = bisect.bisect_right(dkeys, off) - 1
            if i >= 0:
                o, n, sz = derived[i]
                if off < o + sz:
                    return n if o == off else '%s+0x%x' % (n, off - o)
            return 'f_%x' % off
        i = bisect.bisect_right(bkeys, off) - 1
        if i < 0:
            return '+0x%x' % off
        o, n, _ = base[i]
        return n if o == off else '%s+0x%x' % (n, off - o)

    scale = 4
    out = []
    for line in open(args[0]):
        m = re.match(r'\S.*\((\w[\w\s]*?)\s*(\**)param_1[,)]', line)
        if m:
            t = m.group(1).split()[-1]
            scale = {'int': 4, 'undefined4': 4, 'uint': 4, 'float': 4, 'char': 1, 'undefined': 1, 'byte': 1,
                     'short': 2, 'undefined2': 2}.get(t, 4) if m.group(2) else 1
        line = re.sub(r'\(\s*int\s*\)\s*param_1\s*\+\s*(0x[0-9a-f]+|\d+)',
                      lambda mm: '&this->' + name(int(mm.group(1), 0)), line)
        line = re.sub(r'(?<![*\w])param_1\s*\+\s*(0x[0-9a-f]+|\d+)',
                      lambda mm: '&this->' + name(int(mm.group(1), 0) * scale), line)
        line = re.sub(r'param_1\[(0x[0-9a-f]+|\d+)\]',
                      lambda mm: 'this->' + name(int(mm.group(1), 0) * scale), line)
        line = re.sub(r'param_1\[(\w+) \+ (0x[0-9a-f]+|\d+)\]',
                      lambda mm: 'this->%s[%s]' % (name(int(mm.group(2), 0) * scale), mm.group(1)), line)
        out.append(line)
    sys.stdout.write(''.join(out))


if __name__ == '__main__':
    main()
