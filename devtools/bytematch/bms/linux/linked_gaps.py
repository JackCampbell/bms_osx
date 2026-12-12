#!/usr/bin/env python3
"""Account for raw Scout .text differences by retail unwind range.

Pairs and address fields are diagnostic candidates only. This does not change
the strict object matcher or treat any nonidentical file as a hash match.
"""
import argparse
from collections import Counter, defaultdict
import csv
from pathlib import Path
import re
import struct
import sys

import capstone
from elftools.dwarf.callframe import FDE
from elftools.elf.elffile import ELFFile

import debug_links
import fnmatch_named
from raw_hashes import differing_bytes


CS = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
DISP = re.compile(r'\[e(?:[abcd]x|[sd]i)(?: \+ e\w\w(?:\*[248])?)? ([+-]) (0x[0-9a-f]+)\]')


class Image:
    def __init__(self, path, symbols, maps=()):
        with path.open('rb') as stream:
            elf = ELFFile(stream)
            if elf['e_machine'] != 'EM_386' or elf.elfclass != 32 or not elf.little_endian:
                raise ValueError('expected i386 ELF')
            section = elf.get_section_by_name('.text')
            self.base, self.text = section['sh_addr'], section.data()
            self.got = elf.get_section_by_name('.got.plt')['sh_addr']
            plt = elf.get_section_by_name('.plt')
            self.plt = range(plt['sh_addr'], plt['sh_addr'] + plt['sh_size'])
            self.data = [(s['sh_addr'], s['sh_addr'] + s['sh_size'], s.name)
                         for s in elf.iter_sections() if s['sh_flags'] & 2 and not s['sh_flags'] & 4]
            frames = sorted((f['initial_location'], f['address_range'])
                            for f in elf.get_dwarf_info().EH_CFI_entries() if isinstance(f, FDE))
        self.bodies = {}
        end = self.base
        for addr, size in frames:
            if not self.base <= addr < self.base + len(self.text):
                continue  # excludes the PLT
            if not size or addr < end or addr + size > self.base + len(self.text):
                raise ValueError(f'invalid or overlapping .text range at {addr:#x}')
            end = addr + size
            self.bodies[addr] = self.text[addr - self.base:end - self.base]
        if not self.bodies:
            raise ValueError('no .text unwind ranges')
        self.names = defaultdict(set)
        names = fnmatch_named.load_retail(symbols, maps)['names']
        for name, locations in names.items():
            for addr, size in locations:
                if addr in self.bodies and len(self.bodies[addr]) == size:
                    self.names[name].add(addr)

    def data_section(self, addr):
        return next((name for lo, hi, name in self.data if lo <= addr < hi), None)


def unique_pairs(left, right):
    """Reject repeated keys, conflicting aliases and many-to-one claims."""
    forward, reverse = defaultdict(set), defaultdict(set)
    for key in left.keys() & right.keys():
        if len(left[key]) == len(right[key]) == 1:
            a, = left[key]
            b, = right[key]
            forward[a].add(b)
            reverse[b].add(a)
    return {a: b for a, values in forward.items() if len(values) == 1
            for b in values if len(reverse[b]) == 1}


def fields(image, addr, code):
    """Yield non-overlapping candidate i386 PIC operands by byte offset and class."""
    end = addr + len(code)
    for pc, size, op, args in CS.disasm_lite(code, addr):
        i = pc - addr
        insn = code[i:i + size]
        if size < 5:
            continue
        if ((size == 5 and insn[0] in (0xe8, 0xe9))
                or (size == 6 and insn[0] == 0x0f and 0x80 <= insn[1] <= 0x8f)):
            target = pc + size + int.from_bytes(insn[-4:], 'little', signed=True)
            if target in image.plt:
                yield i + size - 4, 'plt'
            elif not addr <= target < end and image.base <= target < image.base + len(image.text):
                yield i + size - 4, 'branch'
        elif op == 'add' and (insn[0] == 5 or (insn[0] == 0x81 and 0xc0 <= insn[1] <= 0xc7)):
            if pc + int.from_bytes(insn[-4:], 'little', signed=True) == image.got:
                yield i + size - 4, 'got'
        elif size == 6 and insn[0] == 0x8d and insn[1] & 0xc7 == 5:
            # ld can relax a GOT load into an absolute lea of a GOTOFF value.
            section = image.data_section(image.got + int.from_bytes(insn[-4:], 'little', signed=True))
            if section:
                yield i + 2, section
        elif '[' in args and (match := DISP.search(args)):
            # The register may not actually hold the GOT. Keep this heuristic
            # separate from branches and exact GOT base calculations.
            delta = int(match[2], 16) * (-1 if match[1] == '-' else 1)
            section = image.data_section(image.got + delta)
            if abs(delta) < 256 and section != '.got':
                continue
            if op == 'lea' and image.base <= image.got + delta < image.base + len(image.text):
                section = '.text'
            word = struct.pack('<i', delta)
            if section and insn.count(word) == 1 and insn.index(word) >= 2:
                yield i + insn.index(word), section


def signature(image, addr):
    raw = image.bodies[addr]
    operands = tuple(fields(image, addr, raw))
    code = bytearray(raw)
    for pos, _ in operands:
        code[pos:pos + 4] = bytes(4)
    return bytes(code), operands


def pair(built, retail):
    named = unique_pairs(built.names, retail.names)
    # Independent of names, look for a unique shape on each remaining side.
    # Keep these candidates separate, even when their bytes agree exactly.
    def remaining(image, taken):
        keys = defaultdict(set)
        for a, code in image.bodies.items():
            if a not in taken and len(code) >= 24:
                key = signature(image, a)
                if len(code) - 4 * len(key[1]) >= 16:
                    keys[key].add(a)
        return keys
    extra = unique_pairs(remaining(built, named), remaining(retail, set(named.values())))
    return named, extra


def compare(built, retail):
    named, extra = pair(built, retail)
    labels = defaultdict(list)
    for name, addrs in built.names.items():
        for a in addrs:
            labels[a].append(name)
    pairs = named | extra
    for a, b in sorted(pairs.items()):
        x, y = built.bodies[a], retail.bodies[b]
        i, j = a - built.base, b - retail.base
        raw = differing_bytes(built.text[j:j + len(y)], y)
        aligned = differing_bytes(x, y)
        counts = Counter()
        if x == y:
            kind = 'identical'
        elif len(x) != len(y):
            kind = 'size'
        else:
            kind = 'other'
            left, operands = signature(built, a)
            if (left, operands) == signature(retail, b):
                kind = 'fields'
                for k, field in operands:
                    diff = differing_bytes(x[k:k + 4], y[k:k + 4])
                    if field == 'branch':
                        target = a + k + 4 + struct.unpack_from('<i', x, k)[0]
                        other = b + k + 4 + struct.unpack_from('<i', y, k)[0]
                        if pairs.get(target) == other:
                            field = 'paired_branch'
                    counts['data' if field.startswith('.') else field] += diff
                if sum(counts.values()) != aligned:
                    raise ValueError('overlapping address fields')
        yield dict(source='name' if a in named else 'shape', kind=kind,
                   built=hex(a), retail=hex(b), built_size=len(x), retail_size=len(y),
                   offset_delta=i - j, raw=raw, aligned=aligned, paired_branch=counts['paired_branch'],
                   branch=counts['branch'], plt=counts['plt'], got=counts['got'], data=counts['data'],
                   names=','.join(sorted(labels[a])))


def summarize(built, retail, rows):
    raw = differing_bytes(built.text, retail.text)
    out = dict(built_text=len(built.text), retail_text=len(retail.text), raw=raw,
               built_ranges=len(built.bodies), retail_ranges=len(retail.bodies),
               retail_body_bytes=sum(map(len, retail.bodies.values())))
    for source in ('name', 'shape'):
        group = [r for r in rows if r['source'] == source]
        out[source + '_pairs'] = len(group)
        out[source + '_bytes'] = sum(r['retail_size'] for r in group)
    for kind in ('identical', 'fields', 'size', 'other'):
        group = [r for r in rows if r['kind'] == kind]
        out[kind] = len(group)
        out[kind + '_moved'] = sum(r['offset_delta'] != 0 for r in group)
        for key in ('retail_size', 'raw', 'aligned'):
            out[kind + '_' + key] = sum(r[key] for r in group)
    for key in ('paired_branch', 'branch', 'plt', 'got', 'data'):
        out[key] = sum(r[key] for r in rows)
    out['outside_pairs_raw'] = raw - sum(r['raw'] for r in rows)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('built', type=Path)
    parser.add_argument('retail', type=Path)
    parser.add_argument('--retail-map', type=Path, action='append', default=[])
    parser.add_argument('--pairs', type=Path, help='write per-pair diagnostics to a new TSV')
    args = parser.parse_args()
    if args.built.samefile(args.retail):
        parser.error('same inode')
    status, companion, _, _ = debug_links.check(args.built)
    if status != 'verified':
        parser.error(status)
    built = Image(args.built, args.built.with_name(companion))
    retail = Image(args.retail, args.retail, args.retail_map)
    rows = list(compare(built, retail))
    if not rows:
        parser.error('no pairs')
    if args.pairs:
        with args.pairs.open('x') as stream:
            writer = csv.DictWriter(stream, rows[0], delimiter='\t', lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows)
    summary = dict(file=args.built.name, **summarize(built, retail, rows))
    writer = csv.DictWriter(sys.stdout, summary, delimiter='\t', lineterminator='\n')
    writer.writeheader()
    writer.writerow(summary)


if __name__ == '__main__':
    main()
