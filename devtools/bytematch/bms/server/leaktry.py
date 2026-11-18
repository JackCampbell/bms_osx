#!/usr/bin/env python3
"""Try the 2018 leak's version of SDK files one TU at a time.

usage: leaktry.py [--keep] [--base VARIANT] path/file.cpp [...]
For each file: three-way merge the leak's changes (SDK MP base 2669e104 -> hl2src leak) into our
file and into its same-stem header when that differs too, recompile the TU with retu.sh against
--base, print the exact-count delta, and revert unless --keep is given and nothing was lost.
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
LEAK = '/Users/yashsingh/p/sco/source-engine-2018-hl2_src'
BASE_REV = '2669e104'


def git(*a, **kw):
    return subprocess.run(['git', '-C', ROOT] + list(a), capture_output=True, **kw)


def merge(path):
    leak = os.path.join(LEAK, path)
    base = git('show', f'{BASE_REV}:{path}').stdout
    if not os.path.exists(leak) or not base:
        return None
    lk = open(leak, 'rb').read()
    if lk.replace(b'\r', b'') == base.replace(b'\r', b'') or not os.path.exists(os.path.join(ROOT, path)):
        return None
    bp, lp = '/tmp/leaktry.base', '/tmp/leaktry.leak'
    open(bp, 'wb').write(base)
    open(lp, 'wb').write(lk)
    orig = open(os.path.join(ROOT, path), 'rb').read()
    r = subprocess.run(['git', 'merge-file', os.path.join(ROOT, path), bp, lp], capture_output=True)
    if r.returncode != 0:
        open(os.path.join(ROOT, path), 'wb').write(orig)
        return False
    return orig


def counts(js):
    d = json.load(open(js))
    named = [r for r in d if r['status'] != 'unnamed']
    return sum(r['status'] == 'exact' for r in named), {r['name'] for r in named if r['status'] == 'exact'}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--keep', action='store_true')
    ap.add_argument('--base', default='m5')
    ap.add_argument('files', nargs='+')
    a = ap.parse_args()
    for f in a.files:
        touched = {}
        for p in (f, os.path.splitext(f)[0] + '.h'):
            o = merge(p)
            if o is False:
                print(f'{f}: conflict in {p}')
            elif o is not None:
                touched[p] = o
        if not touched:
            print(f'{f}: nothing to merge')
            continue
        tu = os.path.basename(f)
        r = subprocess.run([os.path.join(HERE, 'retu.sh'), a.base, 'lk', tu], capture_output=True, text=True,
                           env=dict(os.environ, JOBS='1'))
        obj = os.path.join(ROOT, 'game/server/obj_lk', os.path.splitext(tu)[0] + '.o')
        ok = os.path.exists(obj) and os.path.exists(os.path.join(ROOT, 'obj_logs/res/lk.json')) and 'missing' not in r.stderr
        if ok:
            new, ne = counts(os.path.join(ROOT, 'obj_logs/res/lk.json'))
            old, oe = counts(os.path.join(ROOT, 'obj_logs/res/lk.base.json'))
            lost = sorted(oe - ne)
            print(f'{f}: {old} -> {new} ({new - old:+d}), lost {len(lost)} {lost[:3]} [{" ".join(touched)}]')
            keep = a.keep and new > old and not lost
        else:
            print(f'{f}: compile failed [{" ".join(touched)}] {r.stdout.strip()[:300]}')
            keep = False
        if not keep:
            for p, o in touched.items():
                open(os.path.join(ROOT, p), 'wb').write(o)
        if os.path.exists(obj):
            os.remove(obj)
        sys.stdout.flush()


if __name__ == '__main__':
    main()
