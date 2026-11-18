#!/usr/bin/env python3
"""Compare retail ivp CORE sites (Error("IVP Failed at %s %d\\n", __FILE__, __LINE__)) with the
CORE lines of our ivp sources.

usage: corelines.py <retail.so> <src_root>
For each source file named by a retail CORE site, prints retail lines, our CORE lines and the
line offsets that would map one onto the other. Retail sites are found by scanning calls to
Error@plt backwards for `lea r, [ebx+disp]` (file string) and `mov [esp+8], imm` (line).
"""
import sys, os, re, struct, bisect, collections
from elftools.elf.elffile import ELFFile
import capstone


def main():
    so, src = sys.argv[1], sys.argv[2]
    e = ELFFile(open(so, 'rb'))
    got = e.get_section_by_name('.got.plt')['sh_addr']
    text = e.get_section_by_name('.text')
    td, tb = text.data(), text['sh_addr']
    ro = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s.name.startswith('.rodata')]

    def cstr(a):
        for b, d in ro:
            if b <= a < b + len(d):
                return d[a - b:d.find(b'\0', a - b)].decode('latin1')

    plt_error = None
    relplt = e.get_section_by_name('.rel.plt')
    dyn = e.get_section_by_name('.dynsym')
    plt = e.get_section_by_name('.plt')
    for i, r in enumerate(relplt.iter_relocations()):
        if dyn.get_symbol(r['r_info_sym']).name == 'Error':
            plt_error = plt['sh_addr'] + 16 * (i + 1)
    funcs = sorted((s['st_value'], s['st_size'], s.name) for s in e.get_section_by_name('.symtab').iter_symbols()
                   if s['st_info']['type'] == 'STT_FUNC' and s['st_size'])
    starts = [f[0] for f in funcs]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    sites = collections.defaultdict(list)
    for fa, fs, fn in funcs:
        if not (tb <= fa < tb + len(td)):
            continue
        ins = list(md.disasm(td[fa - tb:fa - tb + fs], fa))
        for k, x in enumerate(ins):
            if x.mnemonic != 'call' or not x.op_str.startswith('0x') or int(x.op_str, 16) != plt_error:
                continue
            strs, line = [], None
            for y in reversed(ins[max(0, k - 12):k]):
                if y.mnemonic == 'lea' and 'ebx' in y.op_str:
                    m = re.search(r'\[ebx ([+-]) (0x[0-9a-f]+)\]', y.op_str)
                    if m:
                        d = int(m.group(2), 16) * (1 if m.group(1) == '+' else -1)
                        strs.append(cstr(got + d))
                elif y.mnemonic == 'mov' and y.op_str.startswith('dword ptr [esp + 8], 0x'):
                    line = int(y.op_str.split(', ')[1], 16)
            if 'IVP Failed at %s %d\n' in strs and line is not None:
                f = [s for s in strs if s and s.startswith('/workspace/src/')]
                if f:
                    sites[f[0][len('/workspace/src/'):]].append((line, fn))
    core = re.compile(r'\bCORE\b')
    for rel in sorted(sites):
        p = os.path.join(src, rel)
        ours = []
        if os.path.exists(p):
            for n, l in enumerate(open(p, encoding='latin1'), 1):
                s = l.split('//')[0]
                if core.search(s) and '#define' not in s:
                    ours.append(n)
        rl = sorted({l for l, _ in sites[rel]})
        deltas = collections.Counter()
        for r in rl:
            if ours:
                deltas[min((o - r for o in ours), key=abs)] += 1
        print(f'{rel}: retail {len(rl)} ours {len(ours)} nearest-deltas {dict(deltas)}')
        if '-v' in sys.argv:
            print('   retail', rl)
            print('   ours  ', ours)


main()
