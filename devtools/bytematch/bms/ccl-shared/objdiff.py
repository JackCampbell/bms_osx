#!/usr/bin/env python3
"""List the functions whose masked code differs between two builds of the same objects.

usage: objdiff.py DIR_A DIR_B [obj.o ...]     (default: every .o present in both)
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tumatch as T


def funcs(path):
    return {f['name']: f for f in T.obj_functions(path, refs=True)}


def main():
    a, b = sys.argv[1:3]
    objs = sys.argv[3:] or sorted(set(os.listdir(a)) & set(os.listdir(b)))
    for o in objs:
        if not o.endswith('.o') or not os.path.getsize(os.path.join(a, o)) or not os.path.getsize(os.path.join(b, o)):
            continue
        fa, fb = funcs(os.path.join(a, o)), funcs(os.path.join(b, o))
        changed = [n for n in fa if n in fb and (fa[n]['code'] != fb[n]['code'] or fa[n]['mask'] != fb[n]['mask'])]
        gone, new = sorted(set(fa) - set(fb)), sorted(set(fb) - set(fa))
        print(f'{o}: {len(changed)} changed, {len(gone)} only in A, {len(new)} only in B')
        dm = T.demangle(changed + gone + new)
        for i, n in enumerate(changed):
            print(f'    ~ {fa[n]["size"]:6} -> {fb[n]["size"]:6}  {dm[i]}')
        for i, n in enumerate(gone):
            print(f'    - {fa[n]["size"]:6}  {dm[len(changed) + i]}')
        for i, n in enumerate(new):
            print(f'    + {fb[n]["size"]:6}  {dm[len(changed) + len(gone) + i]}')


if __name__ == '__main__':
    main()
