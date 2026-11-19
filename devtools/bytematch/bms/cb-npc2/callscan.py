#!/usr/bin/env python3
"""List near-miss functions whose call targets differ from retail (cheapest fixes first).

usage: callscan.py TU [TU ...]
For each non-exact retail function of the TU (from obj_logs/npc2/<tu>.json), runs fd and
compares the multiset of call targets on the - (ours) and + (retail) lines.
"""
import collections
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
CALL = re.compile(r'^   ([-+]) +[0-9a-f]+  call (.*)$')


def main():
    for tu in sys.argv[1:]:
        rows = json.load(open(os.path.join(TREE, 'obj_logs', 'npc2', tu + '.json')))
        for r in rows:
            if r['status'] == 'exact' or not r.get('retail') or r['name'].startswith('_GLOBAL__'):
                continue
            out = subprocess.run([os.path.join(HERE, 'fd'), tu, '^' + re.escape(r['name']) + '$'],
                                 capture_output=True, text=True).stdout
            c = {'-': collections.Counter(), '+': collections.Counter()}
            for l in out.splitlines():
                m = CALL.match(l)
                if m:
                    c[m.group(1)][m.group(2)] += 1
            ours, ret = c['-'] - c['+'], c['+'] - c['-']
            if ours or ret:
                print(f"{tu} {r['name']} ({r['size']})")
                for k, v in ours.items():
                    print(f'    ours only  {v}x {k}')
                for k, v in ret.items():
                    print(f'    retail only {v}x {k}')


if __name__ == '__main__':
    main()
