#!/usr/bin/env python3
"""Source-level differences in a module's missed functions (after ccl-world-a's scan.py).

usage: scan.py -m <togl|shaderapidx9|dbg|dx9> <result.json> [--min BYTES] [--grep REGEX] [-v]

For every named_diff function of the render.sh/tu.sh result JSON, compares multisets of direct
callees (by name; unnamed retail targets by address), virtual-call offsets and constants stored to
outgoing argument slots (`mov dword ptr [esp + N], imm`), ours (object file) against retail (name
map). Prints the functions where they differ, largest first; -v lists the differing features.
A callee or constant one side lacks usually means a different call or argument in the source.
"""
import argparse, collections, os, re
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
import capstone
from rdis import Mod, LIB, demangle

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
TREE = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../..'))
OBJ = dict(togl=['togl/obj_r'], shaderapidx9=['materialsystem/shaderapidx9/obj_r'],
           dbg=['materialsystem/stdshaders/obj_rd', 'materialsystem/shaderlib/obj_c'],
           dx9=['materialsystem/stdshaders/obj_r', 'materialsystem/shaderlib/obj_c'])
ARG = re.compile(r'dword ptr \[esp(?: \+ (?:0x[0-9a-f]+|\d+))?\], (0x[0-9a-f]+|\d+)$')
VC = re.compile(r'\[e\w\w(?: \+ (0x[0-9a-f]+|\d+))?\]')
norm = lambda n: re.sub(r'([CD])[12](E)', r'\g<1>1\2', re.sub(r'@plt$', '', n))


def feats(code, base, callee):
    c = collections.Counter()
    for i in cs.disasm(code, base):
        if i.mnemonic == 'call':
            if re.match(r'(0x[0-9a-f]+|\d+)$', i.op_str):
                n = callee(i)
                if n and not n.startswith('__x86.get_pc_thunk'):
                    c['call ' + norm(n)] += 1
            else:
                m = VC.search(i.op_str)
                c['vcall +%#x' % int(m.group(1) or '0', 0) if m else 'vcall reg'] += 1
        elif i.mnemonic == 'mov':
            m = ARG.search(i.op_str)
            if m:
                c['arg %#x' % int(m.group(1), 0)] += 1
    return c


class Obj:
    def __init__(self, path):
        self.elf = ELFFile(open(path, 'rb'))
        self.st = self.elf.get_section_by_name('.symtab')
        self.syms = {s.name: s for s in self.st.iter_symbols() if s['st_info']['type'] == 'STT_FUNC'}
        self.rel = collections.defaultdict(dict)
        for r in self.elf.iter_sections():
            if isinstance(r, RelocationSection) and r['sh_info']:
                for x in r.iter_relocations():
                    self.rel[r['sh_info']][x['r_offset']] = self.st.get_symbol(x['r_info_sym']).name
        self.byaddr = collections.defaultdict(dict)
        for s in self.syms.values():
            if isinstance(s['st_shndx'], int):
                self.byaddr[s['st_shndx']][s['st_value']] = s.name

    def feats(self, name):
        s = self.syms.get(name)
        if s is None or not isinstance(s['st_shndx'], int):
            return None
        sec, rel, loc = s['st_shndx'], self.rel[s['st_shndx']], self.byaddr[s['st_shndx']]
        code = self.elf.get_section(sec).data()[s['st_value']:s['st_value'] + s['st_size']]
        def callee(i):
            n = rel.get(i.address + 1)
            if n:
                return n
            t = int(i.op_str, 16)
            if n == '':
                t -= i.address + 1
            return loc.get(t, i.op_str)
        return feats(code, s['st_value'], callee)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('json')
    ap.add_argument('--min', type=int, default=200)
    ap.add_argument('--grep')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    import json
    M = Mod(LIB[a.m])
    objs = {}
    rows = []
    for r in json.load(open(a.json)):
        if r['status'] != 'named_diff' or not r.get('retail') or r['size'] < a.min:
            continue
        if a.grep and not re.search(a.grep, r['name']):
            continue
        path = next((p for d in OBJ[a.m] for p in [os.path.join(TREE, d, r['obj'])] if os.path.exists(p)), None)
        if not path:
            continue
        o = objs.setdefault(path, Obj(path))
        fo = o.feats(r['name'])
        if fo is None:
            continue
        ad = int(r['retail'], 16)
        size = M.fde.get(ad) or M.sizes.get(ad, 0)
        def callee(i):
            t = int(i.op_str, 16)
            b = M.read(t, 4)
            if len(b) == 4 and b[0] == 0x8b and b[2] == 0x24 and b[3] == 0xc3:
                return '__x86.get_pc_thunk'
            return M.names.get(t) or M.plt.get(t & ~15) or i.op_str
        fr = feats(M.read(ad, size), ad, callee)
        if fo == fr:
            continue
        d = [(k, fo[k], fr[k]) for k in sorted(set(fo) | set(fr)) if fo[k] != fr[k]]
        rows.append((size, r['size'], r['obj'], r['name'], d))
    rows.sort(key=lambda x: -x[0])
    dm = demangle(sorted({x[3] for x in rows} | {k[5:] for x in rows for k, _, _ in x[4] if k.startswith('call ')}))
    for size, ours, obj, name, d in rows:
        print(f'{size:6} {ours:6}  {obj:28} {dm.get(name, name)[:100]}  ({len(d)} diffs)')
        if a.v:
            for k, co, cr in d:
                kk = 'call ' + dm.get(k[5:], k[5:]) if k.startswith('call ') else k
                print(f'{"":14}ours {co:3} retail {cr:3}  {kk[:110]}')


if __name__ == '__main__':
    main()
