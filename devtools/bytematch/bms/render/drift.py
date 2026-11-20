#!/usr/bin/env python3
"""Per-function address drift of one object against retail, in our .text order.

usage: drift.py <result.json> <obj.o> <retail map> [--upto HEXADDR]
Prints our offset, retail address, (retail - ours) delta, sizes and status; a change in
delta between neighbours locates size or order differences that move later code
(alignment padding and gas relaxation are file-level)."""
import json, subprocess, sys
res, obj, mp = sys.argv[1:4]
upto = int(sys.argv[sys.argv.index('--upto') + 1], 16) if '--upto' in sys.argv else None
base = obj.rsplit('/', 1)[-1]
fs = {f['name']: f for f in json.load(open(res)) if f['obj'] == base}
rsz = {}
for l in open(mp):
    p = l.split('\t')
    try: rsz[int(p[0], 16)] = int(p[2])
    except (ValueError, IndexError): pass
out = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-nm', '-n', '-S', '--defined-only', obj],
                     capture_output=True, text=True).stdout
prev = None
for l in out.splitlines():
    p = l.split()
    if len(p) < 4 or p[2] not in 'tTW' or p[3] not in fs: continue
    a = int(p[0], 16)
    if a == 0 and p[2] == 'W': continue
    if upto is not None and a > upto: break
    f = fs[p[3]]
    r = int(f['retail'], 16) if f.get('retail') else None
    d = r - a if r is not None else None
    mark = '' if d == prev else ' <'
    if d is not None: prev = d
    print(f"{a:6x} {f['retail'] or '-':>9} {d if d is None else hex(d):>9} {int(p[1],16):5d} {rsz.get(r,'-')!s:>5} {f['status']:10s} {p[3][:80]}{mark}")
