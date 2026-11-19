#!/usr/bin/env python3
"""Print functions from a gdec.sh/nsc.py decompile by header regex.

usage: gfn.py <decompile.c> <regex> [<regex> ...]
       gfn.py <decompile.c> --list
Headers look like `// ==== 0xADDR Class::Name(args)`; each regex is searched in the header.
"""
import re
import sys


DT_REL = 0x123dc   # server_srv.so .rel.dyn: Ghidra prints `this + off` as `&__DT_REL[i].r_xxx + this`


def dtrel(m):
    off = DT_REL + int(m.group(1), 16) * 8 + (4 if m.group(2) == 'r_info' else 0)
    return '%s + 0x%x' % (m.group(3), off)


def main():
    text = open(sys.argv[1], errors='replace').read()
    text = re.sub(r'\(int\)&__DT_REL\[0x([0-9a-f]+)\]\.(r_offset|r_info) \+ (\w+)', dtrel, text)
    parts = re.split(r'(?m)^(?=// ==== 0x)', text)
    if sys.argv[2] == '--list':
        for p in parts:
            if p.startswith('// ===='):
                print(p.splitlines()[0][8:], len(p.splitlines()))
        return
    rxs = [re.compile(r) for r in sys.argv[2:]]
    for p in parts:
        if p.startswith('// ====') and any(r.search(p.splitlines()[0]) for r in rxs):
            sys.stdout.write(p)


if __name__ == '__main__':
    main()
