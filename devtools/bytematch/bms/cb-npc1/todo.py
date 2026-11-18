#!/usr/bin/env python3
"""Non-exact retail functions of a TU up to a size, with their annotated Ghidra decompile.

usage: todo.py TU_BASENAME [MAXSIZE] [--names]
Reads dec/<TU>.c from dectu.sh and the lane objects in game/server/obj_npc1.
"""
import os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
LIM = int(os.environ.get('LIM', '60'))
DEC = '/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/dec'


def main():
    tu = sys.argv[1]
    mx = int(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2].isdigit() else 400
    names_only = '--names' in sys.argv
    only = next((a.split('=',1)[1] for a in sys.argv if a.startswith('--only=')), None)
    out = subprocess.run([sys.executable, os.path.join(HERE, 'tumatch.py'), '--tu', tu + '.cpp', '--misses'],
                         capture_output=True, text=True).stdout
    want = {}
    for l in out.split('\n'):
        m = re.match(r'\s+(0x[0-9a-f]+)\s+(\d+)\s+\w+\s+(missing|diff)\s+(.*)$', l)
        if m and int(m.group(2)) <= mx and (not only or re.search(only, m.group(4))):
            want[int(m.group(1), 16)] = (int(m.group(2)), m.group(3), m.group(4).strip())
    if names_only:
        for a, (sz, st, rest) in sorted(want.items()):
            print(f'{a:#x} {sz:5} {st:7} {rest}')
        return
    txt = open(os.path.join(DEC, tu + '.c')).read()
    for chunk in txt.split('// ==== ')[1:]:
        a = int(chunk.split()[0], 16)
        if a not in want:
            continue
        sz, st, rest = want[a]
        body = []
        for l in chunk.split('\n')[1:]:
            if re.match(r'^\s+(?:[\w\*]+ )+\*?\w+(\s*\[\d+\])?;$', l) or not l.strip() or 'WARNING: Inlined function' in l:
                continue
            body.append(l)
        print(f'//## {sz} {st} {rest}')
        print('\n'.join(body[:LIM] + (['  ... (%d more lines)' % (len(body) - LIM)] if len(body) > LIM else [])))


if __name__ == '__main__':
    main()
