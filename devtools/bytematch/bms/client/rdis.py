#!/usr/bin/env python3
"""Print the disassembly of retail client.so functions, annotated with map names.

usage: rdis.py <addr|name> [...]       (name: exact mangled or demangled from client.lnx.csv)
       rdis.py --fields <addr> [reg]   (sorted [reg + disp] offsets the function touches)

Calls and GOT-relative references are annotated with the map name (and confidence) of the
target or the C string they point at.
"""
import csv, re, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from client_tus import Retail, DEPOT, MAP, cstr
import capstone

_cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_cs.syntax = capstone.CS_OPT_SYNTAX_INTEL


def load():
    fns, byname = {}, {}
    for r in csv.DictReader(open(MAP.replace('.map', '.csv'))):
        a = int(r['address'], 16)
        fns[a] = r
        if r['name']:
            byname[r['name']] = a
            byname[r['demangled']] = a
    return fns, byname


def label(fns, a):
    r = fns.get(a)
    if not r:
        return None
    return f"{r['demangled'] or 'sub_%x' % a} [{r['confidence'] or '-'}]"


def dis(R, fns, addr):
    size = int(fns[addr]['size'])
    print(f"== {addr:#x} size {size} {label(fns, addr)}")
    for ins in _cs.disasm(R.code(addr, size), addr):
        note = ''
        m = re.search(r'0x[0-9a-f]+', ins.op_str)
        if ins.mnemonic in ('call', 'jmp') and m:
            t = int(m.group(0), 16)
            if not addr <= t < addr + size:
                note = label(fns, t) or ''
        else:
            m = re.search(r'\[e(?:bx|cx|dx|ax|si|di) ([+-]) (0x[0-9a-f]+)\]', ins.op_str)
            if m:
                d = int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)
                t = R.got + d
                if R.robase <= t < R.robase + len(R.ro):
                    s = cstr(R.ro, t - R.robase, 1)
                    note = repr(s) if s else f'rodata {t:#x}'
                elif d < -0x1000 or d > 0x1000:
                    note = f'{t:#x}'
        print(f"  {ins.address:x}: {ins.mnemonic:6} {ins.op_str:44} {('; ' + note) if note else ''}")


def fields(R, fns, addr, reg):
    size = int(fns[addr]['size'])
    offs = set()
    for ins in _cs.disasm(R.code(addr, size), addr):
        for m in re.finditer(r'\[%s(?: \+ (0x[0-9a-f]+|\d+))?\]' % reg, ins.op_str):
            offs.add(int(m.group(1), 0) if m.group(1) else 0)
    print(' '.join(f'{o}' for o in sorted(offs)))


def main():
    R = Retail(DEPOT)
    fns, byname = load()
    args = sys.argv[1:]
    if args and args[0] == '--fields':
        fields(R, fns, int(args[1], 16), args[2] if len(args) > 2 else 'esi')
        return
    for a in args:
        addr = int(a, 16) if a.startswith('0x') else byname[a]
        dis(R, fns, addr)


if __name__ == '__main__':
    main()
