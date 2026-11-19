#!/usr/bin/env python3
"""Put game/shared/bms TUs at their client link slots in game/client/client_bms.vpc.

usage: vpc_slots.py [--objdir DIR] [slot ...]

Replaces the stub line bms\\init_<slot>_*.cpp with $SRCDIR\\game\\shared\\bms\\<file>.cpp for
each given slot (default: every slot of slots.SHARED whose object exists in DIR, default
game/client/obj_ccls). Slot 24 has no stub: it goes right before slot 25. Slot 32 is the
existing bms_shareddefs.cpp line, so its stub is dropped. Slot 63 (bms/hl_gamemovement.cpp, a
copy of hl2/hl_gamemovement.cpp) replaces the hl2 line at the top of the project.
"""
import argparse, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from slots import SHARED, TREE  # noqa: E402

VPC = os.path.join(TREE, 'game/client/client_bms.vpc')


def line_for(name):
    return '\t\t\t$File\t"$SRCDIR\\game\\shared\\bms\\%s.cpp"\n' % name


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--objdir', default=os.path.join(TREE, 'game/client/obj_ccls'))
    ap.add_argument('slots', nargs='*', type=int)
    a = ap.parse_args()
    want = a.slots or [s for s, n in SHARED.items() if os.path.exists(os.path.join(a.objdir, n + '.o'))]
    lines = open(VPC).readlines()
    have = ''.join(lines)
    for s in sorted(want):
        name = SHARED[s]
        stub = re.compile(r'"bms\\init_%04d[^"]*\.cpp"' % s)
        idx = next((i for i, l in enumerate(lines) if stub.search(l)), None)
        if s == 32:
            if idx is not None:
                del lines[idx]
            continue
        if '\\game\\shared\\bms\\%s.cpp"' % name in have and s != 63:
            continue
        if s == 24:
            nxt = next(i for i, l in enumerate(lines)
                       if re.search(r'init_0025|shared\\bms\\bms_ammodef\.cpp', l))
            lines.insert(nxt, line_for(name))
            continue
        if s == 63:
            lines = [l for l in lines if 'shared\\hl2\\hl_gamemovement.cpp' not in l]
            idx = next((i for i, l in enumerate(lines) if stub.search(l)), None)
        if idx is None:
            print('no stub for slot', s, file=sys.stderr)
            continue
        lines[idx] = line_for(name)
    open(VPC, 'w').writelines(lines)


if __name__ == '__main__':
    main()
