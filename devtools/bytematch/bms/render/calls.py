#!/usr/bin/env python3
"""Direct-call counts of one function, ours (object file) against retail (name map), to see which
helpers GCC inlined or kept out of line and which calls one side lacks.

usage: calls.py -m <togl|shaderapidx9|dbg|dx9> <obj.o> <mangled symbol> [--seq]
--seq prints both call sequences side by side instead of counts; --virt adds indirect calls by vtable offset.
"""
import sys, re, argparse, difflib, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone
from rdis import Mod, LIB, demangle

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def ours(path, sym):
    elf = ELFFile(open(path, 'rb'))
    st = elf.get_section_by_name('.symtab')
    s = next(x for x in st.iter_symbols() if x.name == sym)
    sec = elf.get_section(s['st_shndx'])
    code = sec.data()[s['st_value']:s['st_value'] + s['st_size']]
    rel = {}
    for r in elf.iter_sections():
        if isinstance(r, RelocationSection) and r['sh_info'] == s['st_shndx']:
            for x in r.iter_relocations():
                rel[x['r_offset']] = st.get_symbol(x['r_info_sym']).name
    loc = {x['st_value']: x.name for x in st.iter_symbols()
           if x['st_shndx'] == s['st_shndx'] and x['st_info']['type'] == 'STT_FUNC'}
    out = []
    for i in cs.disasm(code, s['st_value']):
        if i.mnemonic == 'call' and re.match(r'(0x[0-9a-f]+|\d+)$', i.op_str):
            n = rel.get(i.address + 1)
            if n == '':
                n = loc.get(int(i.op_str, 0) - i.address - 1, '?')
            elif n is None:
                n = loc.get(int(i.op_str, 0), '?')
            out.append(n)
        elif i.mnemonic == 'call' and VIRT:
            out.append(virt(i.op_str))
    return out


VIRT = False


def virt(op):
    m = re.search(r'\[e\w\w(?: \+ (0x[0-9a-f]+|\d+))?\]', op)
    return f'vcall +{int(m.group(1) or "0", 0):#x}' if m else 'call ' + op


def retail(M, sym):
    ad = next(a for a, n in M.names.items() if n == sym)
    size = M.fde.get(ad) or M.sizes[ad]
    out = []
    for i in cs.disasm(M.read(ad, size), ad):
        if i.mnemonic == 'call' and i.op_str.startswith('0x'):
            t = int(i.op_str, 16)
            out.append(M.names.get(t) or M.plt.get(t & ~15) or i.op_str)
        elif i.mnemonic == 'call' and VIRT:
            out.append(virt(i.op_str))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('obj')
    ap.add_argument('sym')
    ap.add_argument('--seq', action='store_true')
    ap.add_argument('--virt', action='store_true', help='also count indirect calls by vtable offset')
    a = ap.parse_args()
    global VIRT
    VIRT = a.virt
    norm = lambda n: re.sub(r'@plt$|^__x86\.get_pc_thunk.*|^_GLOBAL_OFFSET_TABLE_$', lambda m: '' if m.group(0) == '@plt' else 'thunk', n)
    o = [norm(x) for x in ours(a.obj, a.sym)]
    r = [norm(x) for x in retail(Mod(LIB[a.m]), a.sym)]
    dm = demangle(sorted(set(o + r)))
    if a.seq:
        for l in difflib.unified_diff([dm.get(x, x) for x in o], [dm.get(x, x) for x in r], 'ours', 'retail', n=2, lineterm=''):
            print(l)
        return
    co, cr = collections.Counter(o), collections.Counter(r)
    print(f"{'ours':>5} {'retail':>6}  callee")
    for k in sorted(set(co) | set(cr), key=lambda k: (co[k] == cr[k], k)):
        print(f"{co[k]:5} {cr[k]:6}  {dm.get(k, k)[:110]}{'' if co[k] == cr[k] else '   <--'}")


if __name__ == '__main__':
    main()
