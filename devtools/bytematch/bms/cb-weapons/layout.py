#!/usr/bin/env python3
"""Member offsets of a class (including inherited members) from an object compiled with -g.

usage: layout.py <obj.o> <class> [0xoffset ...]
Without offsets prints every member as `offset size owner::name`; with offsets prints the member
covering each offset.
"""
import sys
from elftools.elf.elffile import ELFFile


def main():
    obj, cls = sys.argv[1], sys.argv[2]
    want = [int(x, 16) for x in sys.argv[3:]]
    dw = ELFFile(open(obj, 'rb')).get_dwarf_info()
    types = {}
    for cu in dw.iter_CUs():
        for die in cu.iter_DIEs():
            if die.tag in ('DW_TAG_class_type', 'DW_TAG_structure_type') and 'DW_AT_name' in die.attributes \
                    and 'DW_AT_declaration' not in die.attributes:
                types.setdefault(die.attributes['DW_AT_name'].value.decode(), die)

    def size_of(die):
        while die is not None:
            if 'DW_AT_byte_size' in die.attributes:
                return die.attributes['DW_AT_byte_size'].value
            if die.tag == 'DW_TAG_array_type':
                n = 1
                for c in die.iter_children():
                    if 'DW_AT_upper_bound' in c.attributes:
                        n *= c.attributes['DW_AT_upper_bound'].value + 1
                return n * size_of(die.get_DIE_from_attribute('DW_AT_type'))
            if 'DW_AT_type' not in die.attributes:
                return 0
            die = die.get_DIE_from_attribute('DW_AT_type')
        return 0

    rows = []

    def walk(die, base, owner):
        for c in die.iter_children():
            loc = c.attributes.get('DW_AT_data_member_location')
            if loc is None:
                continue
            off = base + loc.value
            t = c.get_DIE_from_attribute('DW_AT_type')
            if c.tag == 'DW_TAG_inheritance':
                walk(types.get(t.attributes['DW_AT_name'].value.decode(), t), off,
                     t.attributes['DW_AT_name'].value.decode())
            elif c.tag == 'DW_TAG_member':
                rows.append((off, size_of(t), owner, c.attributes['DW_AT_name'].value.decode()))

    walk(types[cls], 0, cls)
    rows.sort()
    if not want:
        for r in rows:
            print(f'{r[0]:#06x} {r[1]:5} {r[2]}::{r[3]}')
        return
    for w in want:
        hit = [r for r in rows if r[0] <= w < r[0] + max(r[1], 1)]
        print(f'{w:#x}: ' + (', '.join(f'{r[2]}::{r[3]} @{r[0]:#x}+{w - r[0]}' for r in hit) or '-'))


if __name__ == '__main__':
    main()
