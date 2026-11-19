#!/usr/bin/env python3
"""Try source variants of one TU and report the status of chosen functions for each.

usage: [TU=<basename>] variants.py <file path> <variants.py-spec> [function substring ...]
(TU compiles and measures another TU, for header variants)

The spec file defines VARIANTS = [(name, [(old, new), ...]), ...]. Each variant applies its
replacements to the pristine file, compiles the TU with cc.sh and prints tumatch.py -v lines that
contain any of the given substrings. The pristine file is restored afterwards.
"""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
PY = os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python')


def main():
    path, spec = sys.argv[1], sys.argv[2]
    pats = sys.argv[3:]
    ns = {}
    exec(open(spec).read(), ns)
    orig = open(path).read()
    tu = os.environ.get('TU') or os.path.basename(path)[:-4]
    try:
        for name, reps in ns['VARIANTS']:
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
            open(path, 'w').write(s)
            err = subprocess.run([os.path.join(HERE, 'cc.sh'), tu], env=dict(os.environ, JOBS='1'),
                                 capture_output=True, text=True).stdout
            if 'error' in err:
                print(f'{name}: compile error\n{err[:600]}')
                continue
            out = subprocess.run([PY, os.path.join(HERE, 'tumatch.py'), '-v', tu],
                                 capture_output=True, text=True).stdout.splitlines()
            print(f'{name}: {out[0]}')
            for l in out[1:]:
                if any(p in l for p in pats):
                    print('   ' + l[:150])
    finally:
        open(path, 'w').write(orig)


if __name__ == '__main__':
    main()
