#!/usr/bin/env python3
"""Try source variants in one TU and score functions by masked diff lines.
usage: vartry.py SPEC.py [NAME ...] [--keep NAME]
SPEC.py defines FUNC (fd.py regex) and VARIANTS = {name: [(old, new), ...]} (applied to the current file;
'base' is always scored first), optionally FILE (TU path relative to the tree; default TU 275).
MASK=1 in the environment scores masked diff lines (ndiff.py -m: registers and stack offsets ignored)."""
import os, re, subprocess, sys
T = '/Users/yashsingh/.t3/worktrees/source-engine/t3-50d9a7f0-6b1bf00d70a5f273'
S = '/Volumes/Storage/sco/bms-survey/ccl-hud-scratch'
args = sys.argv[1:]
spec = {}
exec(open(args.pop(0)).read(), spec)
REL = spec.get('FILE', 'game/client/bms/init_0275_bms_ui_controllerinfo.cpp')
F = T + '/' + REL
OBJ = T + '/game/client/obj_hud/' + REL.rsplit('/', 1)[1][:-4] + '.o'
keep = None
if '--keep' in args:
    i = args.index('--keep'); keep = args[i + 1]; del args[i:i + 2]
orig = open(F).read()
V = {'base': []}
V.update(spec['VARIANTS'])
names = args or list(V)
if 'base' not in names and not keep:
    names = ['base'] + names
def apply(name):
    s = orig
    for old, new in V[name]:
        if old not in s:
            raise SystemExit(f'{name}: pattern not found: {old[:80]!r}')
        s = s.replace(old, new, 1)
    return s
def score(name):
    open(F, 'w').write(apply(name))
    r = subprocess.run([T + '/devtools/bytematch/bms/ccl-hud/cc.sh', REL],
                       capture_output=True, text=True)
    if r.returncode or 'rror' in r.stdout + r.stderr:
        return 'FAILED ' + (r.stdout + r.stderr)[-600:]
    out = []
    for fn in spec['FUNC'].split('|'):
        o = subprocess.run([T + '/devtools/bytematch/.venv-bms/bin/python', T + '/devtools/bytematch/bms/ccl-hud/fd.py',
                            OBJ, fn, '4000'],
                           capture_output=True, text=True, cwd=T).stdout
        p = f'{S}/vt-{name}-{re.sub(r"[^A-Za-z0-9]", "", fn)[:20]}.txt'
        open(p, 'w').write(o)
        nd = subprocess.run(['python3', S + '/ndiff.py'] + (['-m'] if os.environ.get('MASK') else []) + [p],
                            capture_output=True, text=True).stdout
        n = sum(1 for l in nd.splitlines() if l[:1] in '+-' and l[:3] not in ('+++', '---'))
        m = re.search(r'ours=(\d+)', o)
        out.append(f"{fn}: size {m.group(1) if m else '?'} ndiff {n}")
    return '; '.join(out)
try:
    for n in ([keep] if keep else names):
        print(f'{n:12} {score(n)}', flush=True)
finally:
    if keep:
        open(F, 'w').write(apply(keep))
    else:
        open(F, 'w').write(orig)
