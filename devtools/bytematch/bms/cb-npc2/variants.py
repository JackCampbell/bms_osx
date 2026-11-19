#!/usr/bin/env python3
"""Try source variants of one TU and report how close a function gets.

usage: variants.py TU SYMBOL_REGEX VARIANTS.py
VARIANTS.py defines VARIANTS = [(name, [(old, new), ...]), ...]; each variant is applied to
game/server/bms/TU.cpp (or the tree file in $SRC, e.g. a header) on its own (old must occur),
compiled with tu.sh and scored by the number
of differing lines fd prints for SYMBOL_REGEX. The file is restored afterwards.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))


def score(tu, sym):
    out = subprocess.run([os.path.join(HERE, 'fd'), tu, sym], capture_output=True, text=True).stdout
    blocks = re.split(r'(?m)^(?=== )', out)
    blocks = [b for b in blocks if b.strip()]
    if len(blocks) > 1:
        # several symbols matched: score the one that differs, if any
        blocks = [b for b in blocks if 'same instruction stream' not in b] or blocks
    out = blocks[0] if blocks else ''
    head = out.splitlines()[0] if out else ''
    if 'same instruction stream' in out:
        return 0, head
    return sum(1 for l in out.splitlines() if re.match(r'^   [-+] ', l)), head


def main():
    tu, sym, vfile = sys.argv[1:4]
    ns = {}
    exec(open(vfile).read(), ns)
    src = os.path.join(TREE, os.environ['SRC']) if os.environ.get('SRC') else \
        os.path.join(TREE, 'game', 'server', 'bms', tu + '.cpp')
    backup = os.path.join(TREE, 'obj_logs', 'npc2', os.path.basename(src) + '.variants-orig')
    if os.path.exists(backup):
        print(f'restoring {tu}.cpp from an interrupted run')
        os.replace(backup, src)
    orig = open(src).read()
    open(backup, 'w').write(orig)
    env = dict(os.environ, JOBS='1')
    try:
        for name, reps in [('base', [])] + ns['VARIANTS']:
            s = orig
            ok = True
            for old, new in reps:
                if old not in s:
                    print(f'{name}: pattern not found: {old[:60]!r}')
                    ok = False
                    break
                s = s.replace(old, new)
            if not ok:
                continue
            open(src, 'w').write(s)
            r = subprocess.run([os.path.join(HERE, 'tu.sh'), tu], capture_output=True, text=True, env=env)
            if 'compile errors' in r.stdout:
                print(f'{name}: compile errors')
                continue
            n, head = score(tu, sym)
            print(f'{name}: {n} diff lines  {head}', flush=True)
    finally:
        open(src, 'w').write(orig)
        os.remove(backup)
        subprocess.run([os.path.join(HERE, 'tu.sh'), tu], capture_output=True, text=True, env=env)


if __name__ == '__main__':
    main()
