#!/usr/bin/env python3
"""Dump vtables of a retail ELF32 .so with a .symtab (Black Mesa *_srv.so).

usage: vt.py <retail.so> <class-or-regex> [...]
Matches _ZTV symbols whose demangled class name matches; prints slot, address and
(mangled) function name. R_386_RELATIVE slots hold the address in place; R_386_32
slots are resolved through the dynamic symbol.
"""
import sys, re, struct, subprocess
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def main():
    e = ELFFile(open(sys.argv[1], 'rb'))
    syms, funcs = [], {}
    for tn in ('.symtab', '.dynsym'):
        t = e.get_section_by_name(tn)
        for s in t.iter_symbols():
            if s.name.startswith('_ZTV') and s['st_size']:
                syms.append((s.name, s['st_value'], s['st_size']))
            if s['st_info']['type'] == 'STT_FUNC' and s['st_value']:
                funcs.setdefault(s['st_value'], s.name)
    dyn = e.get_section_by_name('.dynsym')
    rel32 = {}
    for sec in e.iter_sections():
        if isinstance(sec, RelocationSection):
            for r in sec.iter_relocations():
                if r['r_info_type'] == 1 and r['r_info_sym']:
                    rel32[r['r_offset']] = dyn.get_symbol(r['r_info_sym']).name
    names = sorted(set(syms))
    dem = subprocess.run(['c++filt'], input='\n'.join(n for n, _, _ in names), capture_output=True,
                         text=True).stdout.split('\n')
    pats = [re.compile(p) for p in sys.argv[2:]]
    for (n, a, sz), d in zip(names, dem):
        cls = d.replace('vtable for ', '')
        if not any(p.fullmatch(cls) or p.search(cls) and p.pattern.startswith('^') for p in pats):
            continue
        for sec in e.iter_sections():
            if sec['sh_addr'] <= a < sec['sh_addr'] + sec['sh_size'] and sec['sh_type'] != 'SHT_NOBITS':
                data = sec.data()[a - sec['sh_addr']:a - sec['sh_addr'] + sz]
                break
        print(f'== {cls} ({n}) size {sz}')
        for i in range(0, sz, 4):
            v = struct.unpack_from('<I', data, i)[0]
            fn = rel32.get(a + i) or funcs.get(v, hex(v) if v else '0')
            print(f'  [{i // 4 - 2:3}] +{i:#05x} {fn}')


main()
