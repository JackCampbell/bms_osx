#!/usr/bin/env python3
"""Group offdiff.py --per-fn output by class: recurring ours->retail displacement shifts.

usage: offdiff.py <retail> <objs> --per-fn | byclass.py [min_count]
"""
import sys, re, collections

minc = int(sys.argv[1]) if len(sys.argv) > 1 else 2
cls = collections.defaultdict(collections.Counter)
nf = collections.Counter()
for line in sys.stdin:
    if ': ' not in line or line.startswith(('m ', 'i ')):
        continue
    name, rest = line.split(': ', 1)
    mm = re.match(r'_ZNK?(\d+)', name)
    c = name[len(mm.group(0)):len(mm.group(0)) + int(mm.group(1))] if mm else '<free>'
    nf[c] += 1
    for k, a, b in re.findall(r'([mi])(-?0x[0-9a-f]+)->(-?0x[0-9a-f]+)', rest):
        a, b = int(a, 16), int(b, 16)
        if k == 'm' and 0 < a < 0x100000 and 0 < b < 0x100000:
            cls[c][(a, b)] += 1
for c in sorted(nf, key=lambda c: -nf[c]):
    pairs = sorted(cls[c].items())
    print(f"{c} ({nf[c]} fns): " + ' '.join(f"{a:#x}>{b:#x}({b - a:+#x})x{n}" for (a, b), n in pairs if n >= minc)[:1200])
