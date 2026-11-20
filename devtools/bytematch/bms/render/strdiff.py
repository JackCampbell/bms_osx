#!/usr/bin/env python3
"""String-constant diff: retail strings that none of our objects carry, with the retail functions
that reference them and those functions' status in a match result.

usage: strdiff.py -m <togl|shaderapidx9|dbg|dx9> <result.json> <obj dir> ... [--all] [--min N]

A retail string counts as ours when one of our objects' .rodata* strings equals it or ends with it
(the linker merges suffixes). References are GOT-relative operands ([reg +- disp] with GOT + disp
= the string) and absolute words in data sections. By default only strings referenced from a
function that the match result pairs with one of our objects are printed (other strings belong to
static libraries we don't measure); --all prints every retail-only string.
"""
import sys, os, re, json, argparse, glob, bisect
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod, LIB, demangle

PR = set(range(32, 127)) | {9, 10, 13}


def cstrings(data, base, minlen):
    out, i = [], 0
    while i < len(data):
        j = data.find(b'\0', i)
        if j < 0:
            break
        s = data[i:j]
        if len(s) >= minlen and all(c in PR for c in s):
            out.append((base + i, s))
        i = j + 1
    return out


def ours_strings(dirs, minlen):
    S = set()
    for d in dirs:
        for f in glob.glob(os.path.join(d, '*.o')):
            e = ELFFile(open(f, 'rb'))
            for sec in e.iter_sections():
                if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
                    for _, s in cstrings(sec.data(), 0, 1):
                        S.add(s)
    return S


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('result')
    ap.add_argument('objdirs', nargs='+')
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--min', type=int, default=4)
    a = ap.parse_args()
    M = Mod(LIB[a.m])
    ours = ours_strings(a.objdirs, a.min)
    tails = {b''}
    for s in ours:
        for k in range(len(s)):
            tails.add(s[k:])
    suff = {t for t in tails if len(t) >= a.min}
    ro = M.elf.get_section_by_name('.rodata')
    # up to 4 leading bytes may be non-string data glued to the string (e.g. 'zD/proc/meminfo')
    ret = [(ad, s) for ad, s in cstrings(ro.data(), ro['sh_addr'], a.min)
           if not any(s[k:] in suff for k in range(min(5, len(s) - a.min + 1)))]
    want = {ad: s for ad, s in ret}
    # every address inside a retail-only string maps to it (references may point into the middle)
    starts = sorted(want)
    def owner(t):
        k = bisect.bisect_right(starts, t) - 1
        if k >= 0 and t < starts[k] + len(want[starts[k]]):
            o = t - starts[k]
            if o > 0 and want[starts[k]][o:] in tails:  # a tail we have, merged into this string
                return None
            return starts[k]
        return None
    fstarts = sorted(M.fde)
    def func(ad):
        k = bisect.bisect_right(fstarts, ad) - 1
        return fstarts[k] if k >= 0 and ad < fstarts[k] + M.fde[fstarts[k]] else None
    refs = {}
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    rx = re.compile(r'\[e[a-z]{2} ([+-]) (0x[0-9a-f]+)\]')
    ptrs, rel = {}, set()
    for sec in M.elf.iter_sections():
        if isinstance(sec, RelocationSection):
            for r in sec.iter_relocations():
                if r['r_info_type'] == 8:  # R_386_RELATIVE
                    rel.add(r['r_offset'])
    for sec in M.elf.iter_sections():
        if sec.name in ('.data', '.data.rel.ro', '.rodata', '.init_array') or sec.name.startswith('.data.rel'):
            d = sec.data()
            for off in range(0, len(d) - 3, 4):
                if sec['sh_addr'] + off not in rel:
                    continue
                t = int.from_bytes(d[off:off + 4], 'little')
                o = owner(t)
                if o is not None:
                    refs.setdefault(o, set()).add(('data', sec['sh_addr'] + off))
                    ptrs[sec['sh_addr'] + off] = o
    text = M.elf.get_section_by_name('.text')
    for fa in fstarts:
        if not (text['sh_addr'] <= fa < text['sh_addr'] + text['sh_size']):
            continue
        for i in cs.disasm(M.read(fa, M.fde[fa]), fa):
            for m in rx.finditer(i.op_str):
                t = (M.got + int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)) & 0xffffffff
                o = owner(t)
                if o is not None:
                    refs.setdefault(o, set()).add(fa)
                elif t in ptrs and m.group(0).startswith('[ebx'):
                    refs.setdefault(ptrs[t], set()).add(fa)
    res = json.load(open(a.result))
    paired = {}
    for r in res:
        if r.get('retail'):
            paired[int(r['retail'], 16)] = (r['obj'], r['status'])
    dm = demangle([M.names.get(f, '') for fs in refs.values() for f in fs if not isinstance(f, tuple)])
    for ad, s in ret:
        fs = refs.get(ad, set())
        rows = []
        for f in sorted(fs, key=str):
            if isinstance(f, tuple):
                rows.append(f'data@{f[1]:#x}')
                continue
            n = M.names.get(f, f'sub_{f:x}')
            ob, st = paired.get(f, ('-', '-'))
            rows.append(f'{f:#x} {dm.get(n, n)[:90]} [{ob} {st}]')
        if not a.all and not any('[-' not in r and r.startswith('0x') for r in rows):
            continue
        print(f'{ad:#x} {s.decode(errors="replace")[:140]!r}')
        for r in rows or ['(no reference found)']:
            print('    ' + r)


if __name__ == '__main__':
    main()
