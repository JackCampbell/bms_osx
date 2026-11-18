#!/usr/bin/env python3
"""Snapshot the scout g++-4.8 reference objects other lanes built from SDK 2013 MP 0d8dceea
(linux lane, recipe r3) and from the pristine leak's static libraries (symbol lane), as
{object: {src, tree, funcs:[(name, size, bind, section, section index, code, reloc mask)]}}.

Per object the function order is the input-section order ld uses: .text first, then one
.text.<name> COMDAT section per inline/template function, in emission order.

usage: refobjs.py [out.pkl]"""
import collections, glob, os, pickle, sys
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import cfg

LINUX_SDK = '/Volumes/Expansion/mac-ports/blackmesa-work/linux/sdkmp/mp/src'
LEAK_OBJS = '/Volumes/Expansion/mac-ports/blackmesa-work/symbols/objs/leak/leak'
LEAK_DIRS = ['tier1', 'tier2', 'tier3', 'particles', 'bitmap', 'dmxloader', 'mathlib', 'vtf', 'public', 'common']
R_386_GOT32, R_386_GOT32X = 3, 43


def sdk_sources():
    """object basename -> source path for the SDK server makefile (CPPFILES are relative to game/server)."""
    out = {}
    for line in open(f'{cfg.WORK}/ref/sdk_cppfiles.txt'):
        p = line.strip()
        if not p:
            continue
        rel = os.path.normpath(os.path.join('game/server', p))
        out[os.path.splitext(os.path.basename(p))[0]] = rel
    return out


def sec_kind(name):
    if name == '.text':
        return 'text'
    for k in ('unlikely', 'startup', 'exit', 'hot'):
        if name.startswith(f'.text.{k}'):
            return k
    return 'comdat' if name.startswith('.text.') else name


def obj_funcs(path):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        secs, names = {}, {}
        for i, s in enumerate(e.iter_sections()):
            if s['sh_type'] == 'SHT_PROGBITS' and s['sh_flags'] & 0x4:
                secs[i] = s.data()
                names[i] = s.name
        relocs = collections.defaultdict(list)
        for s in e.iter_sections():
            if isinstance(s, RelocationSection) and s['sh_info'] in secs:
                for r in s.iter_relocations():
                    relocs[s['sh_info']].append((r['r_offset'], r['r_info_type']))
        st = e.get_section_by_name('.symtab')
        out = []
        for sym in st.iter_symbols() if st else ():
            if sym['st_info']['type'] != 'STT_FUNC' or sym['st_size'] == 0:
                continue
            idx = sym['st_shndx']
            if not isinstance(idx, int) or idx not in secs:
                continue
            a, n = sym['st_value'], sym['st_size']
            code = bytes(secs[idx][a:a + n])
            mask = bytearray(b'\1' * n)
            for off, typ in relocs[idx]:
                if a <= off < a + n:
                    lo = off - a - (2 if typ in (R_386_GOT32, R_386_GOT32X) else 0)
                    for k in range(max(lo, 0), min(off - a + 4, n)):
                        mask[k] = 0
            out.append(dict(name=sym.name, size=n, bind=sym['st_info']['bind'][4:], sec=sec_kind(names[idx]),
                            sidx=idx, off=a, code=code, mask=bytes(mask)))
        out.sort(key=lambda d: (d['sidx'], d['off']))
        return out


def main(argv):
    out = argv[0] if argv else f'{cfg.WORK}/refobjs.pkl'
    res = {}
    srcs = sdk_sources()
    for p in sorted(glob.glob(f'{LINUX_SDK}/game/server/obj_r3/*.o')):
        b = os.path.basename(p)[:-2]
        res[f'sdk:{srcs.get(b, b)}'] = dict(src=srcs.get(b), tree='sdk', path=p, funcs=obj_funcs(p))
    for lib in ('tier1', 'mathlib'):
        for p in sorted(glob.glob(f'{LINUX_SDK}/{lib}/obj_r3/*.o')):
            b = os.path.basename(p)[:-2]
            res[f'sdk:{lib}/{b}.cpp'] = dict(src=f'{lib}/{b}.cpp', tree='sdk', path=p, funcs=obj_funcs(p))
    for d in LEAK_DIRS:
        for p in sorted(glob.glob(f'{LEAK_OBJS}/{d}/**/*.cpp.o', recursive=True)):
            rel = os.path.relpath(p, LEAK_OBJS)[:-2]
            res[f'leak:{rel}'] = dict(src=rel, tree='leak', path=p, funcs=obj_funcs(p))
    pickle.dump(res, open(out, 'wb'))
    n = sum(len(v['funcs']) for v in res.values())
    print(f'{len(res)} objects, {n} functions -> {out}')


if __name__ == '__main__':
    main(sys.argv[1:])
