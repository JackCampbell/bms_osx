#!/usr/bin/env python3
"""List request patches on every bms-* branch that touch game/server or game/shared, deduplicated by
content, with their state against the working tree (APPLIED, CLEAN, CONFLICT).
usage: reqscan.py [--all] [--dump DIR]   (--all: include APPLIED; --dump: write each unique patch)"""
import argparse, collections, hashlib, os, re, subprocess, sys, tempfile

ap = argparse.ArgumentParser()
ap.add_argument('--all', action='store_true')
ap.add_argument('--dump')
ap.add_argument('--paths', default=r'game/(server|shared)/')
a = ap.parse_args()

def git(*args, **kw):
    return subprocess.run(['git', *args], capture_output=True, **kw)

top = git('rev-parse', '--show-toplevel', text=True).stdout.strip()
os.chdir(top)
branches = [b for b in git('for-each-ref', '--format=%(refname:short)', 'refs/heads/', text=True).stdout.split()
            if b.startswith('bms-')]
pat = re.compile(r'^\+\+\+ b/' + a.paths, re.M)
seen = collections.OrderedDict()
for b in branches:
    ls = git('ls-tree', '--name-only', b, 'devtools/bytematch/bms/requests/', text=True).stdout.split()
    for f in ls:
        if not f.endswith('.patch'):
            continue
        data = git('show', f'{b}:{f}').stdout
        if not pat.search(data.decode('utf-8', 'replace')):
            continue
        h = hashlib.md5(data).hexdigest()
        if h not in seen:
            seen[h] = [os.path.basename(f), data, []]
        seen[h][2].append(b)

rows = []
for h, (name, data, bs) in seen.items():
    with tempfile.NamedTemporaryFile(suffix='.patch', delete=False) as t:
        t.write(data)
    if git('apply', '--reverse', '--check', t.name).returncode == 0:
        st = 'APPLIED'
    elif git('apply', '--check', t.name).returncode == 0:
        st = 'CLEAN'
    else:
        st = 'CONFLICT'
    files = sorted(set(m.group(0)[6:] for m in re.finditer(r'^\+\+\+ b/\S+', data.decode('utf-8', 'replace'), re.M)))
    mine = [x for x in files if re.match(a.paths, x)]
    if a.dump:
        os.makedirs(a.dump, exist_ok=True)
        with open(os.path.join(a.dump, f'{bs[0]}--{name}'), 'wb') as o:
            o.write(data)
    os.unlink(t.name)
    rows.append((st, name, bs, mine, len(files)))

for st, name, bs, mine, n in sorted(rows):
    if st == 'APPLIED' and not a.all:
        continue
    print(f'{st:8} {name}  [{bs[0]}{" +%d" % (len(bs) - 1) if len(bs) > 1 else ""}]  {len(mine)}/{n} files: {" ".join(mine[:6])}')
