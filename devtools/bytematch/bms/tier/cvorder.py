#!/usr/bin/env python3
"""Whole-TU .text layout per cvvar.sh variant: functions whose offset from the TU's first function
differs from a symbol-rich retail module (byte-identical functions can still move when GCC's
emission order changes).

usage: cvorder.py <retail _srv.so> <outdir> <basename> [-v]
"""
import os
import sys

from elftools.elf.elffile import ELFFile


def funcs(path, text_only):
    e = ELFFile(open(path, 'rb'))
    tx = [i for i, s in enumerate(e.iter_sections()) if s.name == '.text'][0]
    return {s.name: s['st_value'] for s in e.get_section_by_name('.symtab').iter_symbols()
            if s['st_info']['type'] == 'STT_FUNC' and (not text_only or s['st_shndx'] == tx)}


def main():
    retail, outdir, base = sys.argv[1:4]
    verbose = '-v' in sys.argv[4:]
    r = funcs(retail, False)
    for v in sorted(os.listdir(outdir)):
        o = os.path.join(outdir, v, base + '.o')
        if not os.path.exists(o):
            continue
        ours = funcs(o, True)
        named = [n for n in ours if n in r]
        r0 = min(r[n] for n in named)
        bad = sorted((n for n in named if r[n] - r0 != ours[n]), key=lambda n: r[n])
        print(f'{v:8} {len(named)}/{len(ours)} named, {len(bad)} misplaced')
        if verbose:
            for n in bad:
                print(f'    {n}  retail +{r[n] - r0:x}  ours +{ours[n]:x}')


main()
