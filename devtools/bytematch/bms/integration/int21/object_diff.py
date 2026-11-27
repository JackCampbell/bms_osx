#!/usr/bin/env python3
"""Every integration 21 object whose loadable contents differ from integration 20's.

changed_code.py compares functions only; this compares each pair of objects section by section
(code, constants, data, initialiser arrays, bss sizes and their relocations by symbol name), so a
data-only change is listed too. Debug information, compiler-generated clone numbers and section
order are ignored.

usage: object_diff.py [jobs]     (from any directory; needs pyelftools)"""
import collections, concurrent.futures, filecmp, glob, io, os, re, struct, sys
from elftools.elf.elffile import ELFFile

B = '/Volumes/Expansion/mac-ports/blackmesa-work'
CLONE = re.compile(r'\.(part|isra|constprop|clone|cold|lto_priv)\.\d+')


def name_of(symbol, elf):
    if symbol['st_info']['type'] == 'STT_SECTION':
        return elf.get_section(symbol['st_shndx']).name
    return symbol.name


def sections(path):
    """{section name: sorted list of (size, bytes or None, relocations)} for allocated sections."""
    elf = ELFFile(io.BytesIO(open(path, 'rb').read()))
    all_sections = list(elf.iter_sections())
    wanted = {i for i, s in enumerate(all_sections)
              if s['sh_flags'] & 2 and s.name != '.eh_frame'}  # SHF_ALLOC; unwind tables follow the code
    symbols = {}  # symbol table section index -> list of names
    relocs = {}
    for s in all_sections:
        if s['sh_type'] != 'SHT_REL' or s['sh_info'] not in wanted:
            continue
        link = s['sh_link']
        if link not in symbols:
            symbols[link] = [CLONE.sub(r'.\1', name_of(x, elf)) for x in all_sections[link].iter_symbols()]
        words = struct.unpack('<%dI' % (s['sh_size'] // 4), s.data())  # Elf32_Rel: offset, info
        relocs[s['sh_info']] = [(words[j], words[j + 1] & 0xff, symbols[link][words[j + 1] >> 8])
                                for j in range(0, len(words), 2)]
    out = collections.defaultdict(list)
    for i, s in enumerate(all_sections):
        if i not in wanted:
            continue
        data = None if s['sh_type'] == 'SHT_NOBITS' else s.data()
        out[CLONE.sub(r'.\1', s.name)].append((s['sh_size'], data, sorted(relocs.get(i, []))))
    return {k: sorted(v, key=repr) for k, v in out.items()}


def compare(rel):
    old, new = os.path.join(B, 'int20/objs', rel), os.path.join(B, 'int21/objs', rel)
    if filecmp.cmp(old, new, shallow=False):
        return rel, 'identical', []
    a, b = sections(old), sections(new)
    diff = sorted(k for k in set(a) | set(b) if a.get(k) != b.get(k))
    return rel, 'differs' if diff else 'same contents', diff


def main():
    rel = lambda v: {os.path.relpath(p, os.path.join(B, v, 'objs'))
                     for p in glob.glob(os.path.join(B, v, 'objs', '*', '*.o'))}
    old, new = rel('int20'), rel('int21')
    count = collections.Counter()
    rows = []
    with concurrent.futures.ProcessPoolExecutor(int(sys.argv[1]) if len(sys.argv) > 1 else 4) as ex:
        for r, status, diff in ex.map(compare, sorted(old & new), chunksize=8):
            count[status] += 1
            if status == 'differs':
                rows.append((r, diff))
    print('objects in both: %d (%s); only int20: %d; only int21: %d' % (
        len(old & new), ', '.join('%s %d' % kv for kv in sorted(count.items())), len(old - new), len(new - old)))
    for r in sorted(old - new):
        print('only int20\t%s' % r)
    for r in sorted(new - old):
        print('only int21\t%s' % r)
    for r, diff in rows:
        print('%s\t%d\t%s' % (r, len(diff), ' '.join(diff[:8]) + (' ...' if len(diff) > 8 else '')))


if __name__ == '__main__':
    main()
