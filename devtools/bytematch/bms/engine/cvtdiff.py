#!/usr/bin/env python3
"""Client engine.so vtable diff: retail slots (layouts lane extraction, sub_ADDR resolved through
the symbol lane's name map) next to ours (clang via layout.sh with the client makefile).

usage: cvtdiff.py <engine/file.cpp> <Class> [table_index]
"""
import os, re, sys, json, subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
RETAIL = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/engine.json'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/engine.lnx.map'


def main():
    src, cls = sys.argv[1], sys.argv[2]
    ti = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    names = {}
    for line in open(MAP):
        if line.startswith('#'):
            continue
        f = line.split('\t')
        try:
            names[int(f[0], 16)] = (f[1], f[3])
        except (ValueError, IndexError):
            pass
    t = json.load(open(RETAIL))['classes'][cls]['tables'][ti]
    rs = []
    for s in t['slots']:
        m = re.match(r'sub_([0-9a-f]+)$', s)
        if m and int(m.group(1), 16) in names:
            n, c = names[int(m.group(1), 16)]
            dm = subprocess.run(['c++filt', n], capture_output=True, text=True).stdout.strip()
            s = f"{dm}  [{c}]"
        rs.append(s)
    out = subprocess.run([os.path.join(HERE, 'layout.sh'), src, cls],
                         env=dict(os.environ, VTABLE='1', MAK=os.environ.get('MAK', 'engine_linux32.mak')),
                         capture_output=True, text=True).stdout
    tabs, cur = [], None
    for line in out.splitlines():
        if line.startswith('---'):
            cur = []
            tabs.append(cur)
        elif cur is not None:
            cur.append(line.split(' ', 1)[1] if ' ' in line else line)
    ours = tabs[ti] if ti < len(tabs) else []
    for i in range(max(len(rs), len(ours))):
        a = ours[i] if i < len(ours) else ''
        b = rs[i] if i < len(rs) else ''
        print(f"{i:3} {a[:70]:70} | {b[:90]}")


if __name__ == '__main__':
    main()
