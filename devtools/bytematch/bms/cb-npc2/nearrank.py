#!/usr/bin/env python3
"""Rank the near misses of the kept TUs by the number of differing lines fd prints (smallest first).

usage: nearrank.py [TU ...]      (default: every TU on the lane list that SPLIT.md doesn't release)
Reads obj_logs/npc2/<tu>.json; prints "LINES TU SYMBOL ours=.. retail=..".
"""
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
LIST = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'files.txt')


def main():
    tus = sys.argv[1:]
    if not tus:
        split = open(os.path.join(HERE, 'SPLIT.md')).read()
        tus = [os.path.basename(l.strip())[:-4] for l in open(LIST) if l.strip()]
        tus = [t for t in tus if f'| game/server/bms/{t}.cpp' not in split]
    rows = []
    for tu in tus:
        js = os.path.join(TREE, 'obj_logs', 'npc2', tu + '.json')
        if not os.path.exists(js):
            continue
        for r in json.load(open(js)):
            if r['status'] == 'exact' or not r.get('retail') or r['name'].startswith('_GLOBAL__'):
                continue
            out = subprocess.run([os.path.join(HERE, 'fd'), tu, '^' + re.escape(r['name']) + '$'],
                                 capture_output=True, text=True).stdout
            n = sum(1 for l in out.splitlines() if re.match(r'^   [-+] ', l))
            head = out.splitlines()[0] if out else ''
            rows.append((n, tu, r['name'], head[head.find('ours='):] if 'ours=' in head else ''))
    for n, tu, name, head in sorted(rows):
        print(n, tu, name, head)


if __name__ == '__main__':
    main()
