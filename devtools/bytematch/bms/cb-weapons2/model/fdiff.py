#!/usr/bin/env python3
"""Hunk diff of one function: our object vs retail server_srv.so, with symbolic operands.

usage: fdiff.py <obj.o> <symbol-regex> [-C context] [--full]
Call/jump targets and %ebx-relative (GOT/GOTOFF) operands are shown as symbol names or
strings on both sides; internal branch targets are blanked, so the diff shows real changes.
The retail image is cached in /tmp (pickle) after the first run.
"""
import argparse
import difflib
import os
import pickle
import re
import struct
import sys

import capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'server'))
from rdis import Image, SO  # noqa: E402

CACHE = '/Volumes/Storage/sco/bms-survey/cb-weapons2-scratch/retail_image.pkl'
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.detail = True
MEMRX = re.compile(r'\[ebx(?: ([+-]) (0x[0-9a-f]+|\d+))?\]')


def _name_at(self, addr, _orig=Image.name_at):
    for a, n, name, _ in self.secs:
        if a <= addr < a + n and name == '.rodata' and name in self.data:
            base, d = self.data[name]
            o = addr - base
            end = d.find(b'\0', o)
            s = d[o:end]
            if 200 <= len(s) < 8000 and all(32 <= c < 127 or c in (9, 10) for c in s):
                return repr(s.decode())
    return _orig(self, addr)


Image.name_at = _name_at


def retail_image():
    if os.path.exists(CACHE) and os.path.getmtime(CACHE) > os.path.getmtime(SO):
        return pickle.load(open(CACHE, 'rb'))
    im = Image(SO)
    im.names = {}
    for n, a, s in im.funcs:
        im.names.setdefault(n, (a, s))
    im.secs = [(a, n, name, None) for a, n, name, _ in im.secs]
    pickle.dump(im, open(CACHE, 'wb'))
    return im


def norm_target(ins, start, size, name):
    op = ins.operands[0] if ins.operands else None
    if op is not None and op.type == capstone.x86.X86_OP_IMM:
        if start <= op.imm < start + size:
            return f'{ins.mnemonic} L'
        return f'{ins.mnemonic} {name(op.imm) if name else hex(op.imm)}'
    return None


def const_str(b, size):
    if b is None:
        return None
    if size == 4:
        return '#%g' % struct.unpack('<f', b[:4])[0]
    if size == 8:
        return '#%g' % struct.unpack('<d', b[:8])[0]
    return '#' + b[:size].hex()


def mem_size(ins):
    for op in ins.operands:
        if op.type == capstone.x86.X86_OP_MEM:
            return op.size
    return 4


def retail_lines(im, addr, size):
    out = []
    cx_pic = False
    for ins in cs.disasm(im.bytes_at(addr, size), addr):
        txt = f'{ins.mnemonic} {ins.op_str}'
        key = txt
        if ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP):
            k = norm_target(ins, addr, size, lambda t: (im.name_at(t) or hex(t)).replace('@plt', ''))
            if k:
                key = k
                cx_pic = cx_pic or k.endswith('get_pc_thunk.cx')
        elif ins.mnemonic == 'add' and (ins.op_str.startswith('ebx, 0x') or (cx_pic and ins.op_str.startswith('ecx, 0x'))):
            key = f'add {ins.op_str[:3]}, GOTPC'
        else:
            if cx_pic:
                txt = txt.replace('[ecx', '[ebx')
            m = MEMRX.search(txt)
            if m:
                disp = int(m.group(2) or '0', 0) * (1 if m.group(1) != '-' else -1)
                t = (im.got + disp) & 0xffffffff
                nm = im.gotent.get(t) or im.name_at(t) or hex(t)
                if nm.startswith('.rodata') and ins.mnemonic != 'lea':
                    nm = const_str(im.bytes_at(t, mem_size(ins)), mem_size(ins)) or nm
                key = MEMRX.sub(f'[{nm}]', txt)
        out.append((ins.address - addr, txt, key))
    return out


class Obj:
    def __init__(self, path):
        self.f = open(path, 'rb')
        e = self.e = ELFFile(self.f)
        self.secs = list(e.iter_sections())
        self.symtab = e.get_section_by_name('.symtab')
        self.syms = list(self.symtab.iter_symbols())
        self.rel = {}
        for s in self.secs:
            if isinstance(s, RelocationSection):
                tgt = s['sh_info']
                for r in s.iter_relocations():
                    self.rel[(tgt, r['r_offset'])] = (r['r_info_type'], self.syms[r['r_info_sym']])
        self.funcs = [(s.name, s['st_shndx'], s['st_value'], s['st_size']) for s in self.syms
                      if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and isinstance(s['st_shndx'], int)]

    def symname(self, sym, addend, ins=None):
        shndx = sym['st_shndx']
        if ins is not None and ins.mnemonic != 'lea' and isinstance(shndx, int) \
                and self.secs[shndx].name.startswith('.rodata') and sym['st_info']['type'] in ('STT_SECTION', 'STT_NOTYPE', 'STT_OBJECT'):
            off = (0 if sym['st_info']['type'] == 'STT_SECTION' else sym['st_value']) + addend
            sz = mem_size(ins)
            d = self.secs[shndx].data()
            if 0 <= off and off + sz <= len(d):
                return const_str(d[off:off + sz], sz)
        if sym['st_info']['type'] != 'STT_SECTION' and isinstance(shndx, int) and sym.name.startswith('.LC'):
            sym_sec = self.secs[shndx]
            if sym_sec.name.startswith('.rodata.str'):
                return self.symname_sec(shndx, sym['st_value'] + addend)
        if sym['st_info']['type'] == 'STT_SECTION':
            sec = self.secs[sym['st_shndx']]
            if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
                d = sec.data()
                end = d.find(b'\0', addend)
                s = d[addend:end]
                if 0 < len(s) < 200 and all(32 <= c < 127 or c in (9, 10) for c in s):
                    return repr(s.decode())
            return f'{sec.name}+{addend:#x}'
        return sym.name + (f'+{addend:#x}' if addend else '')

    def symname_sec(self, shndx, off):
        d = self.secs[shndx].data()
        end = d.find(b'\0', off)
        s = d[off:end]
        if 0 < len(s) < 200 and all(32 <= c < 127 or c in (9, 10) for c in s):
            return repr(s.decode())
        return f'{self.secs[shndx].name}+{off:#x}'

    def lines(self, shndx, start, size):
        data = self.secs[shndx].data()
        code = data[start:start + size]
        local = {s[2]: s[0] for s in self.funcs if s[1] == shndx}
        out = []
        for ins in cs.disasm(code, start):
            txt = f'{ins.mnemonic} {ins.op_str}'
            key = txt
            rel = None
            for k in range(ins.address, ins.address + ins.size):
                if (shndx, k) in self.rel:
                    rel = (k,) + self.rel[(shndx, k)]
            if rel:
                off, typ, sym = rel
                addend = int.from_bytes(data[off:off + 4], 'little', signed=True)
                if typ in (2, 4):          # PC32 / PLT32
                    key = f'{ins.mnemonic} {sym.name}'
                elif typ == 10:            # GOTPC
                    key = f'add {ins.op_str[:3]}, GOTPC'
                elif typ == 9:             # GOTOFF
                    key = MEMRX.sub(f'[{self.symname(sym, addend, ins)}]', txt.replace('[ecx', '[ebx'))
                elif typ in (3, 43):       # GOT32
                    key = MEMRX.sub(f'[{sym.name}@GOT]', txt)
                else:
                    key = txt + f' ; {self.symname(sym, addend)}'
            elif ins.group(capstone.CS_GRP_CALL) or ins.group(capstone.CS_GRP_JUMP):
                k = norm_target(ins, start, size, lambda t: local.get(t, hex(t)))
                if k:
                    key = k
            out.append((ins.address - start, txt, key))
        return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('obj')
    ap.add_argument('pattern')
    ap.add_argument('-C', type=int, default=3)
    ap.add_argument('--full', action='store_true')
    a = ap.parse_args()
    im = retail_image()
    o = Obj(a.obj)
    rx = re.compile(a.pattern)
    clone = re.compile(r'\.(part|isra|constprop)\.\d+$')
    for name, shndx, start, size in o.funcs:
        if not rx.search(name):
            continue
        rname = name
        if rname not in im.names and clone.search(name):
            # GCC numbers clones per TU; take the retail clone of the same function and kind
            base = clone.sub(r'.\1.', name)
            rname = next((n for n in im.names if clone.sub(r'.\1.', n) == base), None)
        if rname not in im.names:
            continue
        raddr, rsize = im.names[rname]
        ours = o.lines(shndx, start, size)
        ret = retail_lines(im, raddr, rsize)
        print(f'== {name} ours={size} retail={rsize} @{raddr:#x}')
        cdn = re.compile(r'([CD])[0-2]E')
        ours = [(o, t, cdn.sub(r'\1xE', k)) for o, t, k in ours]
        ret = [(o, t, cdn.sub(r'\1xE', k)) for o, t, k in ret]
        sm = difflib.SequenceMatcher(None, [x[2] for x in ours], [x[2] for x in ret], autojunk=False)
        if a.full:
            groups = [sm.get_opcodes()]
        else:
            groups = list(sm.get_grouped_opcodes(a.C))
        if not groups or (len(groups) == 1 and all(t == 'equal' for t, *_ in groups[0]) and not a.full):
            print('   (same instruction stream modulo symbols)')
            continue
        for g in groups:
            print('  @@')
            for tag, i1, i2, j1, j2 in g:
                if tag == 'equal':
                    for x in ours[i1:i2]:
                        print(f'      {x[0]:5x}  {x[2]}')
                    continue
                for x in ours[i1:i2]:
                    print(f'   -  {x[0]:5x}  {x[2]}')
                for x in ret[j1:j2]:
                    print(f'   +  {x[0]:5x}  {x[2]}')


if __name__ == '__main__':
    main()
