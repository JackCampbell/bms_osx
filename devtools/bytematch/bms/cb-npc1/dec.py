#!/usr/bin/env python3
"""Print Ghidra decompiles of the functions whose mangled or demangled name matches a regex.
usage: dec.py TU REGEX [REGEX...]     (TU: npc_gonarch, reads $DEC/<TU>.c)
"""
import os, re, subprocess, sys

DEC = os.environ.get('DEC', '/Volumes/Expansion/mac-ports/blackmesa-work/cb-npc1/dec')


def main():
    tu, pats = sys.argv[1], [re.compile(p) for p in sys.argv[2:]]
    text = open(os.path.join(DEC, tu + '.c'), errors='replace').read()
    chunks = re.split(r'(?m)^(?=// ==== 0x)', text)
    names = [re.match(r'// ==== (\S+) (\S+)', c) for c in chunks]
    mangled = [m.group(2) for m in names if m]
    dem = subprocess.run(['c++filt'], input='\n'.join(mangled), capture_output=True, text=True).stdout.split('\n')
    dmap = dict(zip(mangled, dem))
    for c, m in zip(chunks, names):
        if not m:
            continue
        d = dmap.get(m.group(2), '')
        if any(p.search(m.group(2)) or p.search(d) for p in pats):
            print('// ' + d)
            print(c.rstrip() + '\n')


if __name__ == '__main__':
    main()
