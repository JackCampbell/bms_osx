#!/usr/bin/env python3
"""Compile source variants of one TU into obj_cclx and print fd.py's differing-line count for one function.

usage: fdvar.py SRC OBJNAME SYMREGEX RETAIL_ADDR OLD NEW1 [NEW2 ...]
NEW "-" means the unchanged source; SRC is restored at the end.
"""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
PY = os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python')
src, objname, sym, addr, old, *news = sys.argv[1:]
text = open(src).read()
assert text.count(old) == 1, 'OLD occurs %d times' % text.count(old)
env = dict(os.environ, OBJ='obj_cclx')
rel = os.path.relpath(os.path.abspath(src), TREE)
try:
    for new in news:
        open(src, 'w').write(text if new == '-' else text.replace(old, new))
        r = subprocess.run(['bash', os.path.join(HERE, 'cc.sh'), rel], capture_output=True, text=True, env=env,
                           stdin=subprocess.DEVNULL)
        errs = [l for l in (r.stdout + r.stderr).splitlines() if 'error' in l]
        label = new.replace('\n', ' ')[:100]
        if errs:
            print(f'=== ERR {label}\n' + '\n'.join(errs[:5]))
            continue
        obj = os.path.join(TREE, 'game/client/obj_cclx', objname)
        out = subprocess.run([PY, os.path.join(HERE, 'fd.py'), obj, sym, addr], capture_output=True, text=True).stdout
        head = out.splitlines()[0] if out else ''
        print(f"=== {sum(1 for l in out.splitlines() if l.startswith('*')):4} diff lines | {head} | {label}")
finally:
    open(src, 'w').write(text)
