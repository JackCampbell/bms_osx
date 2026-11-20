#!/usr/bin/env python3
"""Annotate `this`-relative stores in a disassembly listing with member names from our object's DWARF.
usage: storenames.py <obj.o with -g> <class name> <listing.s> [this-register, default %esi]
Prints line, offset, value and the member path for each store through the register."""
import re, sys
from elftools.elf.elffile import ELFFile
obj, cls, lst = sys.argv[1:4]; reg = sys.argv[4] if len(sys.argv) > 4 else '%esi'
e = ELFFile(open(obj, 'rb')); d = e.get_dwarf_info()
def name(die):
    a = die.attributes.get('DW_AT_name'); return a.value.decode() if a else '?'
def typedie(die):
    a = die.attributes.get('DW_AT_type')
    return die.cu.get_DIE_from_refaddr(a.value + die.cu.cu_offset) if a else None
def strip(t):
    while t is not None and t.tag in ('DW_TAG_typedef', 'DW_TAG_const_type', 'DW_TAG_volatile_type'): t = typedie(t)
    return t
def size(t):
    t = strip(t)
    if t is None: return 0
    if 'DW_AT_byte_size' in t.attributes: return t.attributes['DW_AT_byte_size'].value
    if t.tag == 'DW_TAG_array_type':
        n = 1
        for c in t.iter_children():
            if c.tag == 'DW_TAG_subrange_type' and 'DW_AT_upper_bound' in c.attributes: n *= c.attributes['DW_AT_upper_bound'].value + 1
        return n * size(typedie(t))
    return 0
def resolve(t, off, path='', depth=0):
    t = strip(t)
    if t is None or depth > 8: return path
    if t.tag == 'DW_TAG_array_type':
        es = size(typedie(t)) or 1
        return resolve(typedie(t), off % es, f'{path}[{off // es}]', depth + 1)
    if t.tag in ('DW_TAG_class_type', 'DW_TAG_structure_type', 'DW_TAG_union_type'):
        best = None
        for c in t.iter_children():
            if c.tag in ('DW_TAG_member', 'DW_TAG_inheritance') and 'DW_AT_data_member_location' in c.attributes:
                o = c.attributes['DW_AT_data_member_location'].value; s = size(typedie(c))
                if o <= off < o + max(s, 1): best = (c, o)
        if best:
            c, o = best
            nm = name(c) if c.tag == 'DW_TAG_member' else name(strip(typedie(c)))
            return resolve(typedie(c), off - o, f'{path}.{nm}', depth + 1)
    return path + (f'+{off:#x}' if off else '')
top = None
for cu in d.iter_CUs():
    for die in cu.iter_DIEs():
        if die.tag == 'DW_TAG_class_type' and name(die) == cls and 'DW_AT_byte_size' in die.attributes: top = die; break
    if top: break
pat = re.compile(r'^\s*([0-9a-f]+):\s+mov([lbw])\s+(\$?[^,]+), (-?0x[0-9a-f]+)?\(' + re.escape(reg) + r'\)')
for i, l in enumerate(open(lst), 1):
    m = pat.search(l)
    if m:
        off = int(m.group(4), 16) if m.group(4) else 0
        print(f'{i:5} {off:#7x} {m.group(3):>12}  {resolve(top, off)}')
