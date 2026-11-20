#!/usr/bin/env python3
"""Reverse string diff: string literals our objects reference that retail's module lacks, with the
functions referencing each and their match status. Extra strings point to code retail removed
(e.g. DX8 shader paths) or to renamed literals.

usage: strextra.py <result.json> <retail .so> <obj.o> [...]
"""
import json, re, subprocess, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

res, so, objs = sys.argv[1], sys.argv[2], sys.argv[3:]
status = {(f['obj'], f['name']): f['status'] for f in json.load(open(res))}
retail = set()
e = ELFFile(open(so, 'rb'))
for s in e.iter_sections():
    if s.name.startswith('.rodata'):
        retail.update(x.decode('latin1') for x in s.data().split(b'\0') if x)
blob = '\0'.join(retail)


def strings_at(data):
    out, i = {}, 0
    while i < len(data):
        j = data.find(b'\0', i)
        if j < 0: break
        if j > i: out[i] = data[i:j].decode('latin1')
        i = j + 1
    return out


for path in objs:
    base = path.rsplit('/', 1)[-1]
    e = ELFFile(open(path, 'rb'))
    secs = list(e.iter_sections())
    symtab = e.get_section_by_name('.symtab')
    syms = list(symtab.iter_symbols())
    strsecs = {i: strings_at(s.data()) for i, s in enumerate(secs) if s.name.startswith('.rodata.str')}
    funcs = {}
    for s in syms:
        if s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] not in ('SHN_UNDEF', 'SHN_ABS'):
            funcs.setdefault(s['st_shndx'], []).append((s['st_value'], s['st_value'] + s['st_size'], s.name))
    hits = {}
    for rs in secs:
        if not isinstance(rs, RelocationSection): continue
        tgt = rs['sh_info']
        if not secs[tgt].name.startswith('.text'): continue
        data = secs[tgt].data()
        for r in rs.iter_relocations():
            sym = syms[r['r_info_sym']]
            sh = sym['st_shndx']
            if sh not in strsecs: continue
            addend = int.from_bytes(data[r['r_offset']:r['r_offset'] + 4], 'little', signed=True)
            off = sym['st_value'] + (addend if sym['st_info']['type'] == 'STT_SECTION' else 0)
            st = strsecs[sh]
            k = max((o for o in st if o <= off), default=None)
            if k is None or off >= k + len(st[k]) + 1: continue
            s = st[k][off - k:]
            if s in retail or s + '\0' in blob + '\0': continue
            fn = next((n for a, b, n in funcs.get(tgt, []) if a <= r['r_offset'] < b), '?')
            hits.setdefault(s, set()).add(fn)
    for s, fns in sorted(hits.items()):
        for fn in sorted(fns):
            print(f'{base:30s} {s[:50]!r:54s} {status.get((base, fn), "-"):10s} {fn[:90]}')
