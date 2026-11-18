#!/usr/bin/env python3
"""Extract vtables and typeinfo from every first-party Black Mesa Linux module.

Writes <scratch>/retail/<module>.json through vtables/extract_elf.py. Modules
with `_ZTV` symbols (the `_srv` builds) are decoded from their symbols; the
stripped ones through an RTTI scan, naming slots with the symbol lane's
`<module>.lnx.retail.map` when one exists.

Usage: retail.py [module ...]
"""
import concurrent.futures
import os
import subprocess
import sys

import paths


def run(rel):
    mod = paths.module_name(rel)
    cmd = [sys.executable, os.path.join(paths.VTABLES, 'extract_elf.py'), '--out', paths.RETAIL]
    m = paths.map_for(mod)
    if m:
        cmd += ['--map', f'{mod}={m}', '--map-methods', ','.join(paths.MAP_METHODS)]
    cmd.append(os.path.join(paths.DEPOT, rel + '.so'))
    r = subprocess.run(cmd, capture_output=True, text=True)
    return (r.stderr.strip() or r.stdout.strip()) + ('' if r.returncode == 0 else f'  [exit {r.returncode}]')


def main():
    want = sys.argv[1:]
    mods = [m for m in paths.MODULES if not want or paths.module_name(m) in want]
    os.makedirs(paths.RETAIL, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(6) as ex:
        for line in ex.map(run, mods):
            print(line)


if __name__ == '__main__':
    main()
