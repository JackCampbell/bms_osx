#!/usr/bin/env python3
"""String-constant diff for the UI modules (after bms-render-r2's strdiff.py): retail strings that no
object of ours carries, read by retail functions our match results pair with one of our functions.

usage: strdiff.py <module> <result.json> [...] --objs <obj dir> [...] [--min N] [--unpaired]

A retail function is paired when a result row names it (exact or named_diff at its address) or found
it at one address. A string is ours when one of our objects' .rodata* strings equals it or ends with
it (the linker merges suffixes). References are `disp(%reg)` operands with GOT + disp inside a
string section, the PIC form GCC emits. --unpaired also lists strings of named retail functions no
result pairs (static libraries we don't measure, or functions we haven't written).
"""
import sys, os, json, glob, argparse, collections
from elftools.elf.elffile import ELFFile
import capstone

BIN = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin'
MAPS = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286'
PR = set(range(32, 127)) | {9, 10, 13}


def cstrings(data, minlen):
    out, i = {}, 0
    while i < len(data):
        j = data.find(b'\0', i)
        if j < 0:
            break
        s = data[i:j]
        if len(s) >= minlen and all(c in PR for c in s):
            out[i] = s
        i = j + 1
    return out


def ours_strings(dirs):
    S = set()
    for d in dirs:
        for f in glob.glob(os.path.join(d, '*.o')):
            e = ELFFile(open(f, 'rb'))
            for sec in e.iter_sections():
                if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
                    S.update(cstrings(sec.data(), 1).values())
    tails = set()
    for s in S:
        for k in range(len(s)):
            tails.add(s[k:])
    return tails


def load_map(mod):
    for ext in ('.lnx.map.r3f', '.lnx.map.r3e', '.lnx.map.r3d', '.lnx.map.r3c', '.lnx.map.r3b', '.lnx.map.r3'):
        path = f'{MAPS}/{mod}{ext}'
        if os.path.exists(path):
            break
    fns = {}
    for line in open(path):
        f = line.rstrip('\n').split('\t')
        if len(f) >= 3 and f[0].startswith('0x') and f[2].isdigit() and int(f[2]):
            fns.setdefault(int(f[0], 16), (f[1], int(f[2])))
    return fns


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('module')
    ap.add_argument('results', nargs='+')
    ap.add_argument('--objs', nargs='+', required=True)
    ap.add_argument('--min', type=int, default=4)
    ap.add_argument('--unpaired', action='store_true')
    a = ap.parse_args()
    e = ELFFile(open(f'{BIN}/{a.module}.so', 'rb'))
    got = e.get_section_by_name('.got.plt')['sh_addr']
    text = e.get_section_by_name('.text')
    tbase, tdata = text['sh_addr'], text.data()
    strs = {}
    for sec in e.iter_sections():
        if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
            for off, s in cstrings(sec.data(), a.min).items():
                strs[sec['sh_addr'] + off] = s
    fns = load_map(a.module)
    paired = {}
    for path in a.results:
        for r in json.load(open(path)):
            at = None
            if r['status'] in ('exact', 'named_diff') and r['retail']:
                at = int(r['retail'], 16)
            elif r.get('found_at') and len(r['found_at']) == 1:
                at = int(r['found_at'][0], 16)
            if at is not None:
                paired.setdefault(at, (r['obj'], r['name'], r['status']))
    ours = ours_strings(a.objs)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    cs.detail = True
    hits = collections.defaultdict(list)
    for addr, (name, size) in sorted(fns.items()):
        if addr not in paired and not a.unpaired:
            continue
        code = tdata[addr - tbase:addr - tbase + size]
        for ins in cs.disasm(code, addr):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base and op.mem.index == 0:
                    va = (got + op.mem.disp) & 0xffffffff
                    s = strs.get(va)
                    if s is not None and s not in ours:
                        hits[addr].append(s)
    for addr in sorted(hits):
        name, size = fns[addr]
        p = paired.get(addr)
        tag = f'{p[0]} {p[2]}' if p else 'UNPAIRED'
        print(f'{addr:#x} {size:5d} {tag:40s} {name}')
        for s in dict.fromkeys(hits[addr]):
            print('      ', s.decode('latin-1')[:150])


if __name__ == '__main__':
    main()
