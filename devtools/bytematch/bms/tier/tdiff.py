#!/usr/bin/env python3
"""Side-by-side disassembly of one function with symbolized calls and data references.

usage: tdiff.py <retail.so> <obj.o> <symbol (exact mangled name or /regex/)> [--retail-only] [-n LINES] [--map retail.map]

Ours: relocation targets are printed in place of the masked fields (call foo, [ebx+@sym]).
Retail: direct call/jmp targets resolve through .symtab and the PLT (.rel.plt), and
ebx-relative displacements (PIC, ebx = .got.plt) resolve to the symbol containing
GOT_PLT + disp, or to the string literal in .rodata, or to the GOT slot's symbol.
"""
import sys, re, os, bisect, itertools, argparse
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'linux'))
import capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.detail = True


class Retail:
    def __init__(self, path):
        self.f = open(path, 'rb')
        e = self.e = ELFFile(self.f)
        self.secs = [(s['sh_addr'], s['sh_size'], s.name, s) for s in e.iter_sections() if s['sh_addr']]
        self.syms = []
        self.byname = {}
        for tn in ('.symtab', '.dynsym'):
            t = e.get_section_by_name(tn)
            if not t:
                continue
            for s in t.iter_symbols():
                if s['st_shndx'] != 'SHN_UNDEF' and s['st_value'] and s.name and s['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT'):
                    self.syms.append((s['st_value'], s['st_size'], s.name))
                    if s['st_info']['type'] == 'STT_FUNC':
                        self.byname.setdefault(s.name, (s['st_value'], s['st_size']))
        self.syms.sort()
        self.addrs = [s[0] for s in self.syms]
        self.gotplt = e.get_section_by_name('.got.plt')['sh_addr']
        self.plt = {}
        self.got = {}
        dynsym = e.get_section_by_name('.dynsym')
        plt = e.get_section_by_name('.plt')
        for s in e.iter_sections():
            if isinstance(s, RelocationSection):
                for r in s.iter_relocations():
                    if r['r_info_sym']:
                        name = dynsym.get_symbol(r['r_info_sym']).name
                        self.got[r['r_offset']] = name
                        if s.name == '.rel.plt':
                            idx = (r['r_offset'] - self.gotplt) // 4 - 3
                            self.plt[plt['sh_addr'] + 16 * (idx + 1)] = name + '@plt'

    def data(self, addr, n):
        for a, sz, name, s in self.secs:
            if a <= addr < a + sz and s['sh_type'] != 'SHT_NOBITS':
                d = s.data()
                return d[addr - a:addr - a + n]
        return None

    def secname(self, addr):
        for a, sz, name, s in self.secs:
            if a <= addr < a + sz:
                return name
        return None

    def sym(self, addr):
        if addr in self.plt:
            return self.plt[addr]
        if addr in self.got:
            return 'GOT[' + self.got[addr] + ']'
        i = bisect.bisect_right(self.addrs, addr) - 1
        if i >= 0:
            a, sz, n = self.syms[i]
            if addr < a + max(sz, 1):
                return n if addr == a else f"{n}+{addr - a:#x}"
        sec = self.secname(addr)
        if sec == '.rodata':
            d = self.data(addr, 48) or b''
            s = d.split(b'\0')[0]
            if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10) for c in s):
                return repr(s.decode())
        return f"{sec}:{addr:#x}" if sec else None


def obj_func(path, name):
    f = open(path, 'rb')
    e = ELFFile(f)
    symtab = e.get_section_by_name('.symtab')
    syms = list(symtab.iter_symbols())
    pat = re.compile(name[1:-1]) if name.startswith('/') else None
    for s in syms:
        if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and (s.name == name or (pat and pat.search(s.name))):
            sec = e.get_section(s['st_shndx'])
            code = sec.data()[s['st_value']:s['st_value'] + s['st_size']]
            rel = {}
            for rs in e.iter_sections():
                if isinstance(rs, RelocationSection) and rs['sh_info'] == s['st_shndx']:
                    for r in rs.iter_relocations():
                        off = r['r_offset'] - s['st_value']
                        if 0 <= off < s['st_size']:
                            t = syms[r['r_info_sym']]
                            tn = t.name or e.get_section(t['st_shndx']).name if isinstance(t['st_shndx'], int) else t.name
                            rel[off] = (tn, r['r_info_type'])
            strs = {}
            return s.name, code, rel, e
    return None


RT = {1: '', 2: '@pc', 3: '@got', 4: '@plt', 9: '@gotoff', 10: '@gotpc'}


def dis_ours(code, rel):
    out = []
    for ins in cs.disasm(code, 0):
        t = f"{ins.mnemonic} {ins.op_str}"
        for off in range(ins.address, ins.address + ins.size):
            if off in rel:
                n, ty = rel[off]
                t += f"  <{n}{RT.get(ty, '@' + str(ty))}>"
        out.append((ins.address, t))
    return out


def dis_retail(R, addr, size):
    code = R.data(addr, size)
    out = []
    for ins in cs.disasm(code, addr):
        t = f"{ins.mnemonic} {ins.op_str}"
        ann = None
        for op in ins.operands:
            if op.type == capstone.x86.X86_OP_IMM and (ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP)):
                if not (addr <= op.imm < addr + size):
                    ann = R.sym(op.imm)
                else:
                    t = f"{ins.mnemonic} {op.imm - addr:#x}"
            elif op.type == capstone.x86.X86_OP_MEM and op.mem.base == capstone.x86.X86_REG_EBX and op.mem.index == 0:
                ann = R.sym(R.gotplt + op.mem.disp)
        if ann:
            t += f"  <{ann}>"
        out.append((ins.address - addr, t))
    return out


def norm(t):
    t = re.sub(r'0x[0-9a-f]+', 'N', t.split('  <')[0])
    return t


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('retail'); ap.add_argument('obj'); ap.add_argument('sym')
    ap.add_argument('-n', type=int, default=400)
    ap.add_argument('--retail-only', action='store_true')
    ap.add_argument('--map', help='ADDR NAME SIZE name map for stripped modules (*.lnx.retail.map)')
    a = ap.parse_args()
    R = Retail(a.retail)
    if a.map:
        for line in open(a.map):
            p = line.split()
            if len(p) >= 3 and not line.startswith('#'):
                R.byname.setdefault(p[1], (int(p[0], 16), int(p[2])))
                R.syms.append((int(p[0], 16), int(p[2]), p[1]))
        R.syms.sort()
        R.addrs = [s[0] for s in R.syms]
    of = obj_func(a.obj, a.sym) if a.obj != '-' else None
    name = of[0] if of else a.sym
    if name not in R.byname:
        print('no retail function', name); return
    addr, size = R.byname[name]
    rd = dis_retail(R, addr, size)
    if a.retail_only or not of:
        print(f"== {name} retail={size} @{addr:#x}")
        for off, t in rd[:a.n]:
            print(f"{off:5x}  {t}")
        return
    from fnmatch_named import obj_functions
    mask = next(f['mask'] for f in obj_functions(a.obj) if f['name'] == name)
    code, rcode = of[1], R.data(addr, size)
    od = dis_ours(code, of[2])
    ends = {o: (od[i + 1][0] if i + 1 < len(od) else len(code)) for i, (o, _) in enumerate(od)}
    print(f"== {name} ours={len(code)} retail={size} @{addr:#x}")
    for x, y in itertools.islice(itertools.zip_longest(od, rd, fillvalue=(None, '')), a.n):
        if x[0] is None or y[0] is None or x[0] != y[0]:
            mark = '* ' if norm(x[1]) != norm(y[1]) else '~ '
        else:
            e = ends[x[0]]
            same = e <= len(rcode) and all(code[k] == rcode[k] or not mask[k] for k in range(x[0], e))
            mark = '  ' if same else '* '
        print(f"{mark}{x[1][:70]:70.70} | {y[1]}")


if __name__ == '__main__':
    main()
