#!/usr/bin/env python3
"""Print every retail CORE site as: file line function (from Error("IVP Failed at %s %d\\n") calls).

usage: retail_core.py <retail.so>
"""
import sys, re
from elftools.elf.elffile import ELFFile
import capstone

e = ELFFile(open(sys.argv[1], 'rb'))
gotplt = e.get_section_by_name('.got.plt')['sh_addr']
text = e.get_section_by_name('.text')
td, tb = text.data(), text['sh_addr']
ro = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s.name.startswith('.rodata')]


def cstr(a):
    for b, d in ro:
        if b <= a < b + len(d):
            return d[a - b:d.find(b'\0', a - b)].decode('latin1')


plt, dyn = e.get_section_by_name('.plt'), e.get_section_by_name('.dynsym')
perr = [plt['sh_addr'] + 16 * (i + 1) for i, r in enumerate(e.get_section_by_name('.rel.plt').iter_relocations())
        if dyn.get_symbol(r['r_info_sym']).name == 'Error'][0]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True
rows = set()
for s in e.get_section_by_name('.symtab').iter_symbols():
    a = s['st_value']
    if s['st_info']['type'] != 'STT_FUNC' or not s['st_size'] or not tb <= a < tb + len(td):
        continue
    ins = list(md.disasm(td[a - tb:a - tb + s['st_size']], a))
    for k, x in enumerate(ins):
        if x.mnemonic != 'call' or x.op_str != hex(perr):
            continue
        strs, line = [], None
        for y in reversed(ins[max(0, k - 12):k]):
            m = re.search(r'\[ebx ([+-]) (0x[0-9a-f]+)\]', y.op_str) if y.mnemonic == 'lea' else None
            if m:
                strs.append(cstr(gotplt + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)))
            elif y.mnemonic == 'mov' and y.op_str.startswith('dword ptr [esp + 8], 0x'):
                line = int(y.op_str.split(', ')[1], 16)
        f = [t for t in strs if t and t.startswith('/workspace/src/')]
        if 'IVP Failed at %s %d\n' in strs and f and line:
            rows.add((f[0][15:], line, s.name))
for r in sorted(rows):
    print(*r)
