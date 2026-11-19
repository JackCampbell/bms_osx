#!/usr/bin/env python3
"""Disassemble retail functions by symbol regex, with call targets and string refs named.

usage: [RMAP=<mod>.lnx.map] rdis.py <retail.so> <symbol-regex> [max_functions]
RMAP adds the symbol lane's names for a stripped module (e.g. engine.so).
"""
import sys, os, re, bisect, subprocess
import capstone
from elftools.elf.elffile import ELFFile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'linux'))
from fnmatch_named import load_retail, retail_bytes


def main():
    path, pat = sys.argv[1], re.compile(sys.argv[2])
    lim = int(sys.argv[3]) if len(sys.argv) > 3 else 5
    R = load_retail(path, [os.environ['RMAP']] if os.environ.get('RMAP') else [], 0.0)
    f = open(path, 'rb'); e = ELFFile(f)
    got = e.get_section_by_name('.got.plt')['sh_addr']
    ro = e.get_section_by_name('.rodata'); rod, roa = ro.data(), ro['sh_addr']
    plt = {}
    rel = e.get_section_by_name('.rel.plt'); dyn = e.get_section_by_name('.dynsym')
    pltsec = e.get_section_by_name('.plt')
    for i, r in enumerate(rel.iter_relocations()):
        plt[pltsec['sh_addr'] + 16 * (i + 1)] = dyn.get_symbol(r['r_info_sym']).name
    byaddr = {}
    for n, l in R['names'].items():
        for a, s in l:
            byaddr.setdefault(a, n)
    names = sorted(R['names'])
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    shown = 0
    raw = re.match(r'@(0x[0-9a-f]+):(\d+)$', sys.argv[2])
    if raw:
        names = ['@']
        R['names']['@'] = [(int(raw.group(1), 16), int(raw.group(2)))]
    for n in names:
        if not raw and not pat.search(n):
            continue
        for a, s in R['names'][n]:
            if retail_bytes(R, a, s) is None:
                continue
            dm = subprocess.run(['c++filt', n], capture_output=True, text=True).stdout.strip()
            print(f"== {dm} @{a:#x} size={s}")
            for i in cs.disasm(retail_bytes(R, a, s), a):
                note = ''
                m = re.search(r'0x([0-9a-f]+)$', i.op_str)
                if i.mnemonic == 'call' and m:
                    t = int(m.group(1), 16)
                    tn = byaddr.get(t) or plt.get(t)
                    if tn:
                        note = subprocess.run(['c++filt', tn], capture_output=True, text=True).stdout.strip()
                m2 = re.search(r'\[e[a-d]x ([+-]) 0x([0-9a-f]+)\]', i.op_str)
                if m2 and 'lea' == i.mnemonic:
                    off = int(m2.group(2), 16) * (1 if m2.group(1) == '+' else -1)
                    t = got + off
                    if roa <= t < roa + len(rod):
                        end = rod.find(b'\0', t - roa)
                        note = repr(rod[t - roa:min(end, t - roa + 60)].decode('latin1'))
                print(f"  {i.address:#x}: {i.mnemonic:6} {i.op_str:40} {note}")
            shown += 1
        if shown >= lim:
            break


if __name__ == '__main__':
    main()
