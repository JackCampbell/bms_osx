#!/usr/bin/env python3
"""Call/reference skeleton of one function, ours vs retail, aligned with difflib.

usage: calls.py <tu-substr|obj.o> <mangled-name> [--diff]
Lists, in address order, every direct call target, virtual call slot ('vcall+0xNN'), and
string / global symbol reference of the function in our object (llvm-objdump relocations) and in
retail server_srv.so (rdis.py annotations), so structural differences show up even when the
instruction-level diff is misaligned.
"""
import collections
import difflib
import itertools
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
PY = os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python')
OBJDUMP = '/opt/homebrew/opt/llvm/bin/llvm-objdump'
sys.path.insert(0, HERE)
import cb  # noqa: E402


def strings_of(obj):
    """.LCn label -> string contents for .rodata.str sections of our object."""
    from elftools.elf.elffile import ELFFile
    out = {}
    with open(obj, 'rb') as f:
        e = ELFFile(f)
        st = e.get_section_by_name('.symtab')
        for s in st.iter_symbols():
            if not s.name.startswith('.LC') or s['st_shndx'] in ('SHN_UNDEF', 'SHN_ABS'):
                continue
            sec = e.get_section(s['st_shndx'])
            if not sec.name.startswith('.rodata.str'):
                continue
            d = sec.data()
            o = s['st_value']
            out[s.name] = d[o:d.index(b'\0', o)].decode('latin1')
    return out


def sym_range(obj, name):
    from elftools.elf.elffile import ELFFile
    with open(obj, 'rb') as f:
        e = ELFFile(f)
        for s in e.get_section_by_name('.symtab').iter_symbols():
            if s.name == name:
                return e.get_section(s['st_shndx']).name, s['st_value'], s['st_value'] + s['st_size']
    sys.exit(f'{name} not in {obj}')


def ours(obj, name):
    sec, lo, hi = sym_range(obj, name)
    txt = subprocess.run([OBJDUMP, '-dr', '--no-show-raw-insn', '-M', 'intel', f'--section={sec}',
                          f'--start-address={lo:#x}', f'--stop-address={hi:#x}', obj],
                         capture_output=True, text=True).stdout
    lcs = strings_of(obj)
    out = []
    lines = txt.splitlines()
    for i, l in enumerate(lines):
        m = re.search(r'call\s+dword ptr \[\w+ \+ (0x[0-9a-f]+|\d+)\]', l)
        if m:
            out.append(f'vcall+{m.group(1)}')
            continue
        m = re.search(r'R_386_(PLT32|PC32)\s+(\S+)', l)
        if m and 'call' in lines[i - 1]:
            if '__x86.get_pc_thunk' not in m.group(2):
                out.append('call ' + m.group(2))
            continue
        m = re.search(r'R_386_GOTOFF\s+(\.LC\d+)', l)
        if m and m.group(1) in lcs:
            out.append("str '" + lcs[m.group(1)][:40] + "'")
    return out


def retail(name):
    txt = subprocess.run([PY, os.path.join(TREE, 'devtools/bytematch/bms/server/rdis.py'), '--max', '1',
                          '^' + re.escape(name) + '$'], capture_output=True, text=True).stdout
    out = []
    for l in txt.splitlines():
        m = re.search(r'call\s+dword ptr \[\w+ \+ (0x[0-9a-f]+|\d+)\]', l)
        if m:
            out.append(f'vcall+{m.group(1)}')
            continue
        m = re.search(r'\bcall\s+0x[0-9a-f]+\s+;\s*(\S+)', l)
        if m:
            n = m.group(1).replace('@plt', '')
            if '__x86.get_pc_thunk' not in n:
                out.append('call ' + n)
            continue
        m = re.search(r";\s*'([^']*)", l)
        if m:
            out.append("str '" + m.group(1)[:40] + "'")
    return out


def main():
    tu, name = sys.argv[1], sys.argv[2]
    if tu.endswith('.o'):
        obj = tu
    else:
        obj = os.path.join(cb.OBJ, cb.objname(cb.select([tu])[0]))
    so, sr = ours(obj, name), retail(name)
    if '--diff' in sys.argv[3:]:
        norm = lambda c: c.replace('C1E', 'C2E').replace('D1E', 'D2E').replace('vcall+0x', 'vcall+')
        a = collections.Counter(norm(x) for x in so)
        b = collections.Counter(norm(x) for x in sr)
        print('ours only:  ', dict(a - b))
        print('retail only:', dict(b - a))
        return
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(a=so, b=sr, autojunk=False).get_opcodes():
        for a, b in itertools.zip_longest(so[i1:i2], sr[j1:j2], fillvalue=''):
            mark = ' ' if tag == 'equal' else '*'
            print(f'{mark} {a[:58]:58} | {b[:58]}')


if __name__ == '__main__':
    main()
