#!/usr/bin/env python3
"""Find functions that differ only in branch encodings (rel8 vs rel32) between two builds.

usage: jscan.py [--list] [--json OUT] A B [B ...]
  A, B: an ELF (.so or .o) with a symbol table, or `ELF=MAP` to name a stripped
  module's functions through an `ADDR NAME SIZE` map (bytematch --retail-map).
  Several B files (e.g. a module's objects) are pooled.

Each function present on both sides is compared instruction by instruction with
immediates and displacements masked (relocations and layout differ between
builds): `same` = identical including branch sizes, `jump` = identical except
that some branches have the other encoding, `other` = different code.
--list prints the `jump` functions with their branch differences.
"""
import json
import re
import sys
from elftools.elf.elffile import ELFFile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

md = Cs(CS_ARCH_X86, CS_MODE_32)
NUM = re.compile(r'0x[0-9a-f]+|\b\d+\b')
WORD = re.compile(r'[a-z]+')


def load(spec):
    """{name: bytes} for one ELF (optionally named through a map)."""
    path, _, mapf = spec.partition('=')
    with open(path, 'rb') as fh:
        if fh.read(4) != b'\x7fELF':
            return {}
    f = ELFFile(open(path, 'rb'))
    out = {}
    if mapf:
        segs = [(s['p_vaddr'], s['p_filesz'], s['p_offset']) for s in f.iter_segments() if s['p_type'] == 'PT_LOAD']
        raw = open(path, 'rb').read()
        for l in open(mapf):
            if l.startswith('#'):
                continue
            p = l.split()
            if len(p) < 3:
                continue
            a, n, sz = int(p[0], 16), p[1], int(p[2])
            for va, fs, off in segs:
                if va <= a < va + fs:
                    out.setdefault(n, raw[off + a - va:off + a - va + sz])
                    break
        return out
    rel = f['e_type'] == 'ET_REL'
    st = f.get_section_by_name('.symtab') or f.get_section_by_name('.dynsym')
    if not st:
        return out
    cache = {}
    for s in st.iter_symbols():
        if s['st_info']['type'] != 'STT_FUNC' or not s['st_size'] or not isinstance(s['st_shndx'], int):
            continue
        sec = s['st_shndx']
        if sec not in cache:
            x = f.get_section(sec)
            cache[sec] = (x.data(), 0 if rel else x['sh_addr'])
        d, base = cache[sec]
        off = s['st_value'] - base
        out.setdefault(s.name, d[off:off + s['st_size']])
    return out


def norm(b):
    """[(key, branch size or None)]"""
    seq = []
    for i in md.disasm(b, 0):
        if i.mnemonic.startswith('j') or i.mnemonic.startswith('loop'):
            seq.append((i.mnemonic, i.size, i.address))
        else:
            regs = ' '.join(WORD.findall(NUM.sub('', i.op_str)))
            seq.append((i.mnemonic + ' ' + regs + ' %d' % i.size, None, i.address))
    return seq


def compare(a, b):
    if a == b:
        return 'same', []
    na, nb = norm(a), norm(b)
    if len(na) != len(nb) or any(x[0] != y[0] for x, y in zip(na, nb)):
        return 'other', []
    diffs = [(k, x[2], x[1], y[2], y[1]) for k, (x, y) in enumerate(zip(na, nb)) if x[1] != y[1]]
    return ('jump' if diffs else 'same'), diffs


def main():
    args = sys.argv[1:]
    show = '--list' in args
    args = [x for x in args if x != '--list']
    jout = None
    if '--json' in args:
        i = args.index('--json')
        jout = args[i + 1]
        del args[i:i + 2]
    if len(args) < 2:
        sys.exit(__doc__)
    A = load(args[0])
    B = {}
    for spec in args[1:]:
        for n, d in load(spec).items():
            B.setdefault(n, d)
    counts = {'same': 0, 'jump': 0, 'other': 0}
    res = {}
    for n in sorted(set(A) & set(B)):
        c, diffs = compare(A[n], B[n])
        counts[c] += 1
        if c == 'jump':
            res[n] = diffs
            if show:
                print('%s  %d/%d B' % (n, len(A[n]), len(B[n])))
                for k, ao, asz, bo, bsz in diffs:
                    print('   #%d  A +0x%x %dB   B +0x%x %dB' % (k, ao, asz, bo, bsz))
    print('common %d: same %d, jump-only %d, other %d' % (len(set(A) & set(B)), counts['same'], counts['jump'], counts['other']))
    if jout:
        json.dump({'counts': counts, 'jump': res}, open(jout, 'w'), indent=0)


if __name__ == '__main__':
    main()
