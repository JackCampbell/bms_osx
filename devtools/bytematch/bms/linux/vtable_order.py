#!/usr/bin/env python3
"""Locate virtual methods in a stripped Scout i386 library by comparing vtable slots.

Requires the build's verified debug companion and matching .data.rel.ro layouts.
Slot correspondence gives candidate addresses only. It cannot prove code equality.
"""
import argparse
import csv
from pathlib import Path
from struct import unpack_from
import sys

from elftools.dwarf.callframe import FDE
from elftools.elf.elffile import ELFFile

import debug_links


R_386_RELATIVE = (8, '')


def word(data, offset):
    if offset < 0 or offset + 4 > len(data):
        raise ValueError(f'word outside section at {offset:#x}')
    return unpack_from('<I', data, offset)[0]


class Image:
    def __init__(self, elf):
        if elf['e_machine'] != 'EM_386' or not elf.little_endian or elf.elfclass != 32:
            raise ValueError('expected a Scout i386 ELF')
        section = elf.get_section_by_name('.data.rel.ro')
        rodata = elf.get_section_by_name('.rodata')
        symbols = elf.get_section_by_name('.dynsym')
        relocations = elf.get_section_by_name('.rel.dyn')
        if None in (section, rodata, symbols, relocations):
            raise ValueError('missing Scout data or relocation section')
        self.base = section['sh_addr']
        self.data = section.data()
        self.ro_base = rodata['sh_addr']
        self.ro = rodata.data()
        self.relocs = {}
        for rel in relocations.iter_relocations():
            offset = rel['r_offset'] - self.base
            if 0 <= offset < len(self.data):
                if offset in self.relocs:
                    raise ValueError(f'duplicate relocation at {offset:#x}')
                self.relocs[offset] = rel['r_info_type'], symbols.get_symbol(rel['r_info_sym']).name
        self.frames = {f['initial_location']: f['address_range']
                       for f in elf.get_dwarf_info().EH_CFI_entries() if isinstance(f, FDE)}

    def relative(self, offset):
        value = word(self.data, offset)
        if self.relocs.get(offset) != R_386_RELATIVE:
            raise ValueError(f'expected a relative relocation at {offset:#x}')
        return value

    def check_type(self, start, name):
        # Itanium ABI primary vtable, then type_info's vptr and name pointer.
        info = self.relative(start + 4) - self.base
        pos = self.relative(info + 4) - self.ro_base
        if (word(self.data, start) != 0 or pos < 0
                or not self.ro.startswith(name[4:].encode() + b'\0', pos)):
            raise ValueError(f'invalid primary vtable or RTTI for {name}')
        return info


def slots(built, retail, tables):
    if len(built.data) != len(retail.data) or built.relocs != retail.relocs:
        raise ValueError('different .data.rel.ro size or relocation layout')
    for name, start, size in tables:
        if size < 8 or size % 4 or start < 0 or start + size > len(built.data):
            raise ValueError(f'invalid vtable bounds for {name}')
        info = built.check_type(start, name)
        if retail.check_type(start, name) != info:
            raise ValueError(f'moved RTTI for {name}')
        for offset in range(start, start + size, 4):
            a, b = word(built.data, offset), word(retail.data, offset)
            if built.relocs.get(offset) != R_386_RELATIVE:
                if a != b:
                    raise ValueError(f'different vtable header or addend at {offset:#x}')
                continue
            if a - built.base == info and b - retail.base == info:
                continue  # RTTI in primary and secondary vtable headers
            if a not in built.frames or b not in retail.frames:
                raise ValueError(f'no unwind range at {name}+{offset - start:#x}')
            yield name, offset - start, a, b, built.frames[a], retail.frames[b]


def compare(binary, reference):
    if binary.samefile(reference):
        raise ValueError('same inode')
    status, companion, _, _ = debug_links.check(binary)
    if status != 'verified':
        raise ValueError(status)
    with binary.open('rb') as a, reference.open('rb') as b:
        built, retail = Image(ELFFile(a)), Image(ELFFile(b))
    tables = []
    names = {}
    with binary.with_name(companion).open('rb') as stream:
        symbols = ELFFile(stream).get_section_by_name('.symtab')
        if symbols is None:
            raise ValueError('missing debug symbol table')
        for sym in symbols.iter_symbols():
            if not sym['st_size']:
                continue
            addr = sym['st_value']
            if sym.name.startswith('_ZTV') and built.base <= addr < built.base + len(built.data):
                tables.append((sym.name, addr - built.base, sym['st_size']))
            if sym['st_info']['type'] == 'STT_FUNC':
                names.setdefault(addr, []).append(sym.name)
    rows = sorted(slots(built, retail, tables), key=lambda row: row[2])
    if not rows:
        raise ValueError('no local virtual function slots')
    return rows, names


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('retail', type=Path)
    args = parser.parse_args()
    try:
        rows, names = compare(args.binary, args.retail)
    except (ValueError, OSError) as error:
        parser.error(str(error))
    out = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
    out.writerow(['vtable', 'byte_offset', 'built', 'retail', 'built_size', 'retail_size', 'built_names'])
    for table, offset, a, b, n, m in rows:
        if a != b or n != m:
            out.writerow([table, hex(offset), hex(a), hex(b), n, m, ','.join(sorted(names.get(a, [])))])
    print(f'{len(rows)} local virtual function slots, '
          f'{sum(a != b for _, _, a, b, _, _ in rows)} changed addresses, '
          f'{sum(n != m for *_, n, m in rows)} changed sizes', file=sys.stderr)


if __name__ == '__main__':
    main()
