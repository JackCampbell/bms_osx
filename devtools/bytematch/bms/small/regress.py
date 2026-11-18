#!/usr/bin/env python3
"""Compare two fnmatch_named.py result sets: functions that became exact and functions that
stopped being exact (by retail address), per module.

usage: regress.py <base_dir_or_prefix> <new_dir_or_prefix> [module ...]
  e.g. regress.py obj_logs/res/s0_ obj_logs/res/w5/w_   (module json = <prefix><module>.json)
"""
import json
import os
import subprocess
import sys

MODS = ['datacache', 'studiorender', 'soundemittersystem', 'scenefilecache', 'shaderapiempty', 'replay',
        'dedicated', 'ivp', 'vphysics']


def load(p):
    if not os.path.exists(p):
        return None
    return {(r['retail'], r['name']): r['status'] for r in json.load(open(p)) if r.get('retail')}


def main():
    a, b = sys.argv[1], sys.argv[2]
    mods = sys.argv[3:] or MODS
    lost_all = []
    for m in mods:
        A, B = load(a + m + '.json'), load(b + m + '.json')
        if A is None or B is None:
            continue
        ea = {k for k, v in A.items() if v == 'exact'}
        eb = {k for k, v in B.items() if v == 'exact'}
        gained, lost = eb - ea, ea - eb
        print(f"{m:20} exact {len(ea):5} -> {len(eb):5}   +{len(gained)} -{len(lost)}")
        lost_all += [(m, k[1]) for k in sorted(lost)]
    if lost_all:
        dm = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(n for _, n in lost_all),
                            capture_output=True, text=True).stdout.split('\n')
        for (m, _), d in zip(lost_all, dm):
            print(f"  LOST {m}: {d}")


if __name__ == '__main__':
    main()
