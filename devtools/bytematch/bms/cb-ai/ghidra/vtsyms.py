#!/usr/bin/env python3
"""Retail vtable slots of a class (server_srv.so), with byte offsets as used by `call [eax+N]`.

usage: vt.py CLASS [OFFSET ...]     (offsets in hex select single slots; default prints all)
Primary table only; secondary tables follow after a '--' line with their offset-to-top.
"""
import bisect, os, struct, subprocess, sys

from elftools.elf.elffile import ELFFile

RETAIL = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
CACHE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '.vt_cache')


def load():
    import pickle
    if os.path.exists(CACHE):
        return pickle.load(open(CACHE, 'rb'))
    e = ELFFile(open(RETAIL, 'rb'))
    secs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
    vts, funcs = {}, {}
    for s in e.get_section_by_name('.symtab').iter_symbols():
        if s.name.startswith('_ZTV') and s['st_size']:
            vts[s.name] = (s['st_value'], s['st_size'])
        elif s['st_info']['type'] == 'STT_FUNC' and s['st_value']:
            funcs.setdefault(s['st_value'], s.name)
    rel = {}
    for s in e.iter_sections():
        if s['sh_type'] == 'SHT_REL':
            st = e.get_section(s['sh_link'])
            for r in s.iter_relocations():
                if r['r_info_sym']:
                    rel[r['r_offset']] = st.get_symbol(r['r_info_sym']).name
    out = {}
    for n, (a, sz) in vts.items():
        words = []
        for b, d in secs:
            if b <= a < b + len(d):
                words = list(struct.unpack_from(f'<{sz // 4}I', d, a - b))
        ents = []
        for i, w in enumerate(words):
            ents.append(rel.get(a + 4 * i) or funcs.get(w) or (hex(w) if w else '0'))
        out[n] = ents
    pickle.dump(out, open(CACHE, 'wb'))
    return out


def dem(names):
    return subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')


def main():
    cls = sys.argv[1]
    want = [int(x, 16) for x in sys.argv[2:]]
    vts = load()
    key = '_ZTV' + (cls if cls[0].isdigit() or cls.startswith('N') else f'{len(cls)}{cls}')
    ents = vts.get(key)
    if ents is None:
        print('no vtable', key)
        return
    d = dem(ents)
    # primary table starts after offset-to-top and typeinfo
    i, tbl, start = 0, 0, 2
    while i < len(ents):
        if i >= 2 and ents[i] == '0' and i + 1 < len(ents) and ents[i + 1].startswith('_ZTI'):
            tbl += 1
            print(f'-- secondary table {tbl}')
            start = i + 2
            i += 2
            continue
        if i >= start:
            off = (i - start) * 4
            if not want or (tbl == 0 and off in want):
                print(f'{off:#6x} {(i - start):4} {d[i]}')
        i += 1


if __name__ == '__main__':
    main()
