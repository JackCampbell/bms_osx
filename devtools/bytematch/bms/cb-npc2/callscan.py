#!/usr/bin/env python3
"""List near-miss functions whose calls or constant arguments differ from retail.

usage: callscan.py TU [TU ...]
For each non-exact retail function of the TU (from obj_logs/npc2/<tu>.json), runs fd and
compares the multisets of call targets, virtual-call offsets and constants stored to outgoing
argument slots on the - (ours) and + (retail) lines. A call or constant one side lacks usually
means a different call or argument in the source rather than layout.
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
VCALL = re.compile(r'^dword ptr \[e[a-ds][xip] \+ (0x[0-9a-f]+|\d+)\]$')
# constants stored to outgoing argument slots (bms-ccl-world-a-r2's scan.py idea)
ARG = re.compile(r'^   ([-+]) +[0-9a-f]+  mov dword ptr \[esp(?: \+ (?:0x[0-9a-f]+|\d+))?\], (0x[0-9a-f]+|\d+)$')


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
                    t = VCALL.sub(r'vcall \1', m.group(2))
                    c[m.group(1)][t] += 1
                    continue
                m = ARG.match(l)
                if m:
                    c[m.group(1)]['arg ' + m.group(2)] += 1
            ours, ret = c['-'] - c['+'], c['+'] - c['-']
            if ours or ret:
                print(f"{tu} {r['name']} ({r['size']})")
                for k, v in ours.items():
                    print(f'    ours only  {v}x {k}')
                for k, v in ret.items():
                    print(f'    retail only {v}x {k}')


if __name__ == '__main__':
    main()
