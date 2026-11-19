#!/usr/bin/env python3
"""Annotate Ghidra output with retail vtable slot names.

usage: vtann.py CLASS IN.c [OUT.c] [VAR=CLASS ...]
Every `(*VAR + 0xNNN)` / `*(VAR + 0xNNN)` call through a vtable pointer gets `/*Slot::Name*/`
appended, for VAR in this-like names (param_1, in_EAX, in_ECX) plus explicit VAR=CLASS pairs.
"""
import json
import re
import sys

RET = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/server_srv.json'


def main():
    R = json.load(open(RET))['classes']
    cls = sys.argv[1]
    src = sys.argv[2]
    out = sys.argv[3] if len(sys.argv) > 3 and '=' not in sys.argv[3] else None
    vars_ = {'param_1': cls, 'in_EAX': cls, 'in_ECX': cls}
    for a in sys.argv[3:]:
        if '=' in a:
            k, v = a.split('=', 1)
            vars_[k] = v
    text = open(src).read()
    rx = re.compile(r'\(\*\*\(code \*\*\)\(\*(?:\(int \*\))?(\w+) \+ (0x[0-9a-f]+|\d+)\)\)')

    def rep(m):
        v, off = m.group(1), int(m.group(2), 0)
        c = vars_.get(v)
        if not c or c not in R:
            return m.group(0)
        slots = R[c]['tables'][0]['slots']
        name = slots[off // 4] if off % 4 == 0 and off // 4 < len(slots) else '?'
        name = re.sub(r'\(.*', '', name)
        return f'{m.group(0)}/*{name}*/'
    text = rx.sub(rep, text)
    if out:
        open(out, 'w').write(text)
    else:
        sys.stdout.write(text)


if __name__ == '__main__':
    main()
