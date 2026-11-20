#!/usr/bin/env python3
"""String-constant diff through data: retail strings that a TU's data (datadesc, send tables, schedule and
activity tables, ConVar and string arrays) points at and that our object for the TU doesn't carry.

usage: strdata.py [--min N] [--all] <obj> [...]
  For each object, its non-weak data symbols are looked up by name in retail's server_srv.so symbol table;
  per retail section, every R_386_RELATIVE pointer between the lowest and highest matched symbol (plus that
  symbol's size) that lands on a printable C string in .rodata is collected. A string counts as ours if it
  ends one of the .rodata strings in the object. --all prints every collected string, not only missing ones.
  Complements strdiff_srv.py, which only sees strings that code reads.
"""
import argparse, collections, os, struct, sys

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
PR = set(range(32, 127)) | {9, 10, 13}


def obj_info(path):
    e = ELFFile(open(path, 'rb'))
    strs, names = set(), set()
    for sec in e.iter_sections():
        if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
            strs |= {s for s in sec.data().split(b'\0') if s}
    st = e.get_section_by_name('.symtab')
    for s in st.iter_symbols():
        if (s['st_info']['type'] == 'STT_OBJECT' and s['st_shndx'] != 'SHN_UNDEF'
                and s['st_info']['bind'] != 'STB_WEAK' and s.name):
            names.add(s.name)
    tails = set()
    for s in strs:
        for k in range(len(s)):
            tails.add(s[k:])
    return tails, names


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('objs', nargs='+')
    ap.add_argument('--min', type=int, default=2)
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()

    e = ELFFile(open(SO, 'rb'))
    secs = [(s.name, s['sh_addr'], s['sh_size'], s) for s in e.iter_sections() if s['sh_addr']]
    ro = e.get_section_by_name('.rodata')
    ro_base, ro_data = ro['sh_addr'], ro.data()

    def sec_of(addr):
        for n, b, sz, s in secs:
            if b <= addr < b + sz:
                return n, b, s
        return None, 0, None

    bysym = collections.defaultdict(list)
    for s in e.get_section_by_name('.symtab').iter_symbols():
        if s['st_info']['type'] == 'STT_OBJECT' and s['st_value']:
            bysym[s.name].append((s['st_value'], s['st_size']))
    rel = []
    for sec in e.iter_sections():
        if isinstance(sec, RelocationSection):
            for r in sec.iter_relocations():
                if r['r_info_type'] == 8:  # R_386_RELATIVE
                    rel.append(r['r_offset'])
    rel.sort()
    import bisect
    datacache = {}

    def word(addr):
        n, b, s = sec_of(addr)
        if s is None or s['sh_type'] == 'SHT_NOBITS':
            return None
        if n not in datacache:
            datacache[n] = s.data()
        return struct.unpack_from('<I', datacache[n], addr - b)[0]

    def cstr(t):
        o = t - ro_base
        if not 0 <= o < len(ro_data):
            return None
        end = ro_data.find(b'\0', o)
        s = ro_data[o:end]
        if len(s) >= a.min and all(c in PR for c in s):
            return s
        return None

    total = 0
    for obj in a.objs:
        tails, names = obj_info(obj)
        ranges = {}
        for n in names:
            hits = bysym.get(n, [])
            if len(hits) != 1:
                continue
            addr, size = hits[0]
            sn, _, _ = sec_of(addr)
            lo, hi = ranges.get(sn, (addr, addr + size))
            ranges[sn] = (min(lo, addr), max(hi, addr + size))
        found = {}
        for sn, (lo, hi) in sorted(ranges.items(), key=lambda kv: kv[1]):
            i = bisect.bisect_left(rel, lo)
            while i < len(rel) and rel[i] < hi:
                w = word(rel[i])
                s = cstr(w) if w is not None else None
                if s is not None and (a.all or s not in tails):
                    found.setdefault(s, (sn, rel[i]))
                i += 1
        print(f'== {os.path.basename(obj)}: ranges ' +
              ', '.join(f'{sn} {lo:#x}-{hi:#x}' for sn, (lo, hi) in sorted(ranges.items())) +
              f'; {len(found)} strings')
        for s, (sn, at) in sorted(found.items(), key=lambda kv: kv[1][1]):
            print(f'  {at:#x} {sn:18} {s.decode("latin-1")[:110]!r}')
        total += len(found)
    print(f'total {total}', file=sys.stderr)


if __name__ == '__main__':
    main()
