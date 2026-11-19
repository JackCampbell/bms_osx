#!/usr/bin/env python3
"""Embedded members a retail factory/constructor builds: offset, then the constructor called on
`this+off` or the vtable stored at `this+off`, plus plain constant stores.

usage: members.py CLASS           (reads CEntityFactory<CLASS>::Create and CLASS::CLASS)
"""
import os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RDIS = os.path.join(HERE, '..', 'server', 'rdis.py')


def demangle(s):
    return subprocess.run(['c++filt'], input=s, capture_output=True, text=True).stdout.strip()


def main():
    cls = sys.argv[1]
    pats = [rf'CEntityFactory<{cls}>::Create\(', rf'^{cls}::{cls}\(']
    out = subprocess.run([sys.executable, RDIS, '--demangled', '--max', '2'] + pats,
                         capture_output=True, text=True).stdout
    this = 'esi'
    regsym = {}
    regoff = {}
    rows = []
    for l in out.split('\n'):
        if l.startswith('=='):
            print(l)
            regsym, regoff = {}, {}
            continue
        m = re.match(r'\s+([0-9a-f]+)\s+(\w+)\s+([^;]*?)\s*(?:;\s*(.*))?$', l)
        if not m:
            continue
        mn, ops, note = m.group(2), m.group(3), m.group(4) or ''
        if mn == 'call' and 'CBaseEntitynwEj' in note:
            this = 'eax'
        if mn == 'mov' and re.match(r'(\w+), eax$', ops) and this == 'eax' and 'call' not in ops:
            this = ops.split(',')[0]
        if mn in ('mov', 'lea'):
            dst, _, src = ops.partition(', ')
            if dst.startswith('dword ptr ['):
                mm = re.match(rf'dword ptr \[{this} \+ (0x[0-9a-f]+)\]', dst)
                if mm:
                    off = int(mm.group(1), 16)
                    if src in regsym:
                        rows.append((off, 'vtable ' + regsym[src]))
                    elif src.startswith('0x') or src == '0':
                        rows.append((off, f'= {src}'))
                    elif src in regoff:
                        rows.append((off, f'= this+{regoff[src]:#x}'))
                    elif src.startswith('e'):
                        rows.append((off, f'= {src}'))
                elif dst == 'dword ptr [esp]' and src in regoff:
                    regoff['arg0'] = regoff[src]
                continue
            if 'ZTV' in note:
                regsym[dst] = demangle(re.sub(r'(@GOT|\+0x[0-9a-f]+)', '', note))
            else:
                regsym.pop(dst, None)
            mm = re.match(rf'\[{this} \+ (0x[0-9a-f]+)\]', src)
            if mn == 'lea' and mm:
                regoff[dst] = int(mm.group(1), 16)
            elif mn == 'lea' and src == f'[{this}]':
                regoff[dst] = 0
            else:
                regoff.pop(dst, None)
        elif mn == 'add' and ops.endswith(', 8'):
            pass
        elif mn == 'call' and note and 'arg0' in regoff:
            d = demangle(note)
            if re.search(r'::(~?)(\w+)::\1?\2\(|C[12]Ev|C[12]E', note) or '::' in d:
                rows.append((regoff['arg0'], 'call ' + d))
            regoff.pop('arg0', None)
    for off, what in rows:
        print(f'  {off:#06x}  {what}')


if __name__ == '__main__':
    main()
