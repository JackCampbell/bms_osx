#!/usr/bin/env python3
"""Compare one class's vtable slot by slot between our linked module and retail's.

usage: vtdiff.py <ours.so> <retail.so> <vtable symbol, e.g. _ZTV15CShaderAPIEmpty>

Both modules must keep local symbols (_srv builds, unstripped links). Each slot's pointer is read
from the file (i386 REL relocations keep the address in place) and named by the function symbol at
that address; prints slots whose names differ, then the counts.
"""
import subprocess, sys
from elftools.elf.elffile import ELFFile

FILT = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'


def slots(path, sym):
    f = ELFFile(open(path, 'rb'))
    st = f.get_section_by_name('.symtab')
    funcs, vt = {}, None
    for s in st.iter_symbols():
        if s['st_info']['type'] == 'STT_FUNC' and s['st_value']:
            funcs.setdefault(s['st_value'], s.name)
        if s.name == sym:
            vt = s
    if vt is None:
        sys.exit('%s: no %s' % (path, sym))
    addr, size = vt['st_value'], vt['st_size']
    for sec in f.iter_sections():
        if sec['sh_addr'] <= addr < sec['sh_addr'] + sec['sh_size'] and sec['sh_type'] != 'SHT_NOBITS':
            data = sec.data()[addr - sec['sh_addr']:addr - sec['sh_addr'] + size]
            break
    ptrs = [int.from_bytes(data[i:i + 4], 'little') for i in range(0, len(data), 4)]
    return [funcs.get(p, '0x%x' % p) for p in ptrs]


def demangle(names):
    out = subprocess.run([FILT], input='\n'.join(names), capture_output=True, text=True).stdout
    return out.splitlines()


a, b = slots(sys.argv[1], sys.argv[3]), slots(sys.argv[2], sys.argv[3])
da, db = demangle(a), demangle(b)
for i in range(max(len(a), len(b))):
    x = da[i] if i < len(a) else '-'
    y = db[i] if i < len(b) else '-'
    if x != y:
        print('%4d  ours %-60s retail %s' % (i, x[:60], y))
print('slots ours %d retail %d' % (len(a), len(b)))
