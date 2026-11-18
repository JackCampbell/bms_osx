#!/usr/bin/env python3
"""Paste-ready acttable_t array of a weapon class, read from server_srv.so.

usage: acttable.py CLASS [...]

Disassembles CLASS::ActivityList(int&) (IMPLEMENT_ACTTABLE: count store, table address via the
GOT base) and names the entries with game/shared/ai_activity.h (needs the cb-weapons-activities
request applied so the enum equals retail).
"""
import os, re, struct, subprocess, sys
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
PY = os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python')
RDIS = os.path.join(TREE, 'devtools/bytematch/bms/server/rdis.py')


def activity_names():
    src = open(os.path.join(TREE, 'game/shared/ai_activity.h')).read()
    body = src[src.index('typedef enum'):src.index('} Activity;')]
    names = re.findall(r'^\s*(ACT_\w+)\s*(?:=\s*[-\w]+)?\s*,', body, re.M)
    return {i - 1: n for i, n in enumerate(names)}


def main():
    e = ELFFile(open(SO, 'rb'))
    secs = [(s['sh_addr'], s) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] == 'SHT_PROGBITS']
    rev = activity_names()
    for cls in sys.argv[1:]:
        mangled = '^_ZN%d%s12ActivityListERi$' % (len(cls), cls)
        dis = subprocess.run([PY, RDIS, mangled], capture_output=True, text=True).stdout
        thunk = re.search(r'([0-9a-f]+)\s+add\s+ecx, (0x[0-9a-f]+)', dis)
        count = int(re.search(r'mov\s+dword ptr \[eax\], (0x[0-9a-f]+|\d+)', dis).group(1), 0)
        off = re.search(r'lea\s+eax, \[ecx ([+-]) (0x[0-9a-f]+)\]', dis)
        got = int(thunk.group(1), 16) + int(thunk.group(2), 16)
        addr = got + int(off.group(2), 16) * (1 if off.group(1) == '+' else -1)
        a, s = next((a, s) for a, s in secs if a <= addr < a + s['sh_size'])
        data = s.data()[addr - a:addr - a + 12 * count]
        print(f'acttable_t\t{cls}::m_acttable[] = \n{{')
        for i in range(count):
            base, act, req = struct.unpack_from('<iiB', data, 12 * i)
            n0, n1 = rev[base], rev[act]
            print(f'\t{{ {n0},{" " * max(1, 32 - len(n0))}{n1},{" " * max(1, 36 - len(n1))}{"true" if req else "false"} }},')
        print('};\n')


if __name__ == '__main__':
    main()
