#!/usr/bin/env python3
"""Compare a class's vtables: retail (layouts lane JSON) vs a compiled object.

usage: vtcmp.py <module> <obj.o> <Class> [-a]
  module: retail JSON name under layouts-scratch/retail (e.g. shaderapiempty_srv)
  Prints an aligned diff of slot names (class qualifiers stripped); -a prints equal runs too.
"""
import sys, os, re, json, difflib, subprocess, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

RETAIL = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail'
FILT = '/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'


def demangle(names):
    out = subprocess.run([FILT], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


def strip(s):
    s = re.sub(r'^(non-virtual thunk to |virtual thunk to )', '', s or '')
    # drop the qualifying class: last '::' before the '('
    p = s.find('(')
    head = s[:p] if p >= 0 else s
    i = head.rfind('::')
    return s[i + 2:] if i >= 0 else s


def mangle_ztv(cls):
    # only simple (non-template, non-nested) names
    return f"_ZTV{len(cls)}{cls}"


def obj_vtable(path, cls):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        st = e.get_section_by_name('.symtab')
        syms = list(st.iter_symbols())
        want = mangle_ztv(cls)
        vt = next((s for s in syms if s.name == want), None)
        if vt is None:
            sys.exit(f"{want} not in {path}")
        sec = e.get_section(vt['st_shndx'])
        rels = {}
        for s in e.iter_sections():
            if isinstance(s, RelocationSection) and e.get_section(s['sh_info']).name == sec.name:
                for r in s.iter_relocations():
                    rels[r['r_offset']] = syms[r['r_info_sym']].name
        data = sec.data()
        start, size = vt['st_value'], vt['st_size']
        words = []
        for off in range(start, start + size, 4):
            v = int.from_bytes(data[off:off + 4], 'little', signed=True)
            words.append((rels.get(off), v))
        return words


def split_tables(words):
    # [offset_to_top, typeinfo, slots...]*; a new table starts at an unrelocated word followed by a typeinfo reloc
    tables, cur = [], None
    i = 0
    while i < len(words):
        name, v = words[i]
        if name is None and i + 1 < len(words) and (words[i + 1][0] or '').startswith('_ZTI'):
            cur = dict(offset_to_top=v, slots=[])
            tables.append(cur)
            i += 2
            continue
        cur['slots'].append(name or f"<{v}>")
        i += 1
    return tables


def main():
    mod, obj, cls = sys.argv[1:4]
    show_all = '-a' in sys.argv
    rj = json.load(open(os.path.join(RETAIL, mod + '.json')))['classes'][cls]
    ours = split_tables(obj_vtable(obj, cls))
    allnames = [n for t in ours for n in t['slots']]
    dm = demangle(allnames)
    for k, rt in enumerate(rj['tables']):
        ot = next((t for t in ours if t['offset_to_top'] == rt['offset_to_top']), None)
        rs = [strip(s) for s in rt['slots']]
        os_ = [strip(dm.get(s, s)) for s in (ot['slots'] if ot else [])]
        print(f"== table {k} offset_to_top={rt['offset_to_top']} retail {len(rs)} slots, ours {len(os_)}")
        sm = difflib.SequenceMatcher(None, os_, rs, autojunk=False)
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == 'equal':
                if show_all:
                    for j in range(j1, j2):
                        print(f"   {j:4} {rs[j]}")
                else:
                    print(f"   {j1:4}..{j2 - 1} equal ({j2 - j1})")
                continue
            for i in range(i1, i2):
                print(f" - ours {i:4} {os_[i]}")
            for j in range(j1, j2):
                print(f" + ret  {j:4} {rs[j]}")


if __name__ == '__main__':
    main()
