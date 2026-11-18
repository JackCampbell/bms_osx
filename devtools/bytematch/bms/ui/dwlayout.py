#!/usr/bin/env python3
"""Print a class's data members with offsets from an object's DWARF (our build, -g2).

usage: dwlayout.py <obj.o> <class name> [--shift OFF:DELTA ...]

--shift prints a second column with the offset a member would have after inserting DELTA
bytes at OFF (e.g. 0xb8:4), to line our members up with retail displacements.
"""
import sys, argparse
from elftools.elf.elffile import ELFFile


def type_name(die):
    t = die.get_DIE_from_attribute('DW_AT_type') if 'DW_AT_type' in die.attributes else None
    suffix = ''
    while t is not None and t.tag in ('DW_TAG_pointer_type', 'DW_TAG_const_type', 'DW_TAG_volatile_type',
                                      'DW_TAG_reference_type', 'DW_TAG_typedef'):
        if t.tag == 'DW_TAG_typedef':
            return t.attributes['DW_AT_name'].value.decode() + suffix
        suffix = {'DW_TAG_pointer_type': '*', 'DW_TAG_reference_type': '&'}.get(t.tag, '') + suffix
        t = t.get_DIE_from_attribute('DW_AT_type') if 'DW_AT_type' in t.attributes else None
    if t is None:
        return 'void' + suffix
    n = t.attributes.get('DW_AT_name')
    return (n.value.decode() if n else t.tag) + suffix


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('obj'); ap.add_argument('cls')
    ap.add_argument('--shift', nargs='*', default=[])
    a = ap.parse_args()
    shifts = [(int(s.split(':')[0], 0), int(s.split(':')[1], 0)) for s in a.shift]
    dw = ELFFile(open(a.obj, 'rb')).get_dwarf_info()
    want = a.cls.split('::')[-1]
    for cu in dw.iter_CUs():
        for die in cu.iter_DIEs():
            if die.tag not in ('DW_TAG_class_type', 'DW_TAG_structure_type'):
                continue
            n = die.attributes.get('DW_AT_name')
            if not n or n.value.decode() != want or 'DW_AT_declaration' in die.attributes:
                continue
            size = die.attributes.get('DW_AT_byte_size')
            print(f"{a.cls}: size {size.value if size else '?'} ({hex(size.value) if size else ''})")
            for c in die.iter_children():
                if c.tag == 'DW_TAG_inheritance':
                    off = c.attributes.get('DW_AT_data_member_location')
                    print(f"  base {type_name(c)} @ {off.value if off else '?'}")
                if c.tag != 'DW_TAG_member' or 'DW_AT_data_member_location' not in c.attributes:
                    continue
                off = c.attributes['DW_AT_data_member_location'].value
                if not isinstance(off, int):
                    continue
                sh = off + sum(d for o, d in shifts if off >= o)
                bits = ''
                if 'DW_AT_bit_size' in c.attributes:
                    bits = f" :{c.attributes['DW_AT_bit_size'].value}"
                name = c.attributes['DW_AT_name'].value.decode() if 'DW_AT_name' in c.attributes else '?'
                col = f'  -> {sh:#6x}' if shifts else ''
                print(f'  {off:#6x}{col}  {type_name(c):32} {name}{bits}')
            return
    sys.exit(f'{a.cls} not found')


if __name__ == '__main__':
    main()
