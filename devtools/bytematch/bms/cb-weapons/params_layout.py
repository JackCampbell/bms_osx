#!/usr/bin/env python3
"""Recover the Black Mesa params structs (weaponParams_t and its nested structs) from server_srv.so.

usage: params_layout.py [STRUCT ...]

Each DmxElementUnpackInit<T>()::unpack table (CS:GO-era DmxElementUnpackStructure_t, 32 bytes per
field: name, default string, type, offset, size, user data, type name, sub-structure) gives field
names, defaults, offsets and sizes; DmxElementUnpackInit<T>() stores the attribute types at
runtime (2 int, 3 float, 4 bool, 5 string, 10 Vector, 29 nested struct). Prints one
BEGIN_DMXELEMENT_UNPACK block and a member list per struct, in table order and offset order.
"""
import os, re, struct, subprocess, sys
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '../../../..'))
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
PY = os.path.join(TREE, 'devtools/bytematch/.venv-bms/bin/python')
RDIS = os.path.join(TREE, 'devtools/bytematch/bms/server/rdis.py')
NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
TYPES = {2: 'int', 3: 'float', 4: 'bool', 5: 'char', 10: 'Vector', 29: 'struct'}
AT = {2: 'AT_INT', 3: 'AT_FLOAT', 4: 'AT_BOOL', 5: 'AT_STRING', 10: 'AT_VECTOR3', 29: 'AT_STRUCT'}


def main():
    e = ELFFile(open(SO, 'rb'))
    secs = [(s['sh_addr'], s) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] == 'SHT_PROGBITS']

    def rd(addr, n):
        a, s = next((a, s) for a, s in secs if a <= addr < a + s['sh_size'])
        return s.data()[addr - a:addr - a + n]

    def cstr(addr):
        if not addr:
            return None
        b = rd(addr, 256)
        return b[:b.index(b'\0')].decode('latin1')

    syms = subprocess.run([NM, '-S', SO], capture_output=True, text=True).stdout.split('\n')
    tables = {}
    for l in syms:
        m = re.match(r'([0-9a-f]+) ([0-9a-f]+) d _ZZ20DmxElementUnpackInitI(\d+)(\w+?)EP27DmxElementUnpackStructure_tPT_E6unpack', l)
        if m:
            name = m.group(4)[:int(m.group(3))]
            tables[name] = (int(m.group(1), 16), int(m.group(2), 16))
    want = sys.argv[1:] or sorted(t for t in tables if t.endswith('Params_t'))
    for name in want:
        base, size = tables[name]
        dis = subprocess.run([PY, RDIS, '^_Z20DmxElementUnpackInitI%d%sEP27DmxElementUnpackStructure_tPT_$' % (len(name), name)],
                             capture_output=True, text=True).stdout
        thunk = re.search(r'([0-9a-f]+)\s+add\s+e[bc]x, (0x[0-9a-f]+)', dis)
        got = int(thunk.group(1), 16) + int(thunk.group(2), 16) if thunk else 0
        types = {}
        for m in re.finditer(r'mov\s+dword ptr \[e[bc]x ([+-]) (0x[0-9a-f]+)\], (0x[0-9a-f]+|\d+)', dis):
            addr = got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)
            if base <= addr < base + size and (addr - base) % 32 == 8:
                types[(addr - base) // 32] = int(m.group(3), 0)
        d = rd(base, size)
        fields = []
        for i in range(size // 32):
            f = struct.unpack_from('<IIiiiIII', d, 32 * i)
            if not f[0]:
                continue
            t = types.get(i, f[2])
            fields.append(dict(name=cstr(f[0]), dflt=cstr(f[1]), type=t, off=f[3], size=f[4],
                               tn=cstr(f[6]) if f[6] else None))
        end = max(x['off'] + x['size'] for x in fields)
        print(f'// {name}: fields end at 0x{end:x}')
        print(f'BEGIN_DMXELEMENT_UNPACK( {name} )')
        for x in fields:
            at = AT.get(x['type'], 'type%d' % x['type'])
            print(f'\tDMXELEMENT_UNPACK_FIELD( "{x["name"]}", "{x["dflt"]}", {at}, ... )\t// +0x{x["off"]:x} size {x["size"]}' + (f' {x["tn"]}' if x['tn'] else ''))
        print('END_DMXELEMENT_UNPACK( ... )')
        for x in sorted(fields, key=lambda x: x['off']):
            t = TYPES.get(x['type'], '?')
            if t == 'char':
                decl = f'char m_{x["name"]}[{x["size"]}];'
            elif t == 'struct':
                decl = f'{x["tn"]}Params_t m_{x["name"]};'
            else:
                decl = f'{t} m_{x["name"]};'
            print(f'\t{decl:56s}// +0x{x["off"]:x}')
        print()


if __name__ == '__main__':
    main()
