#!/usr/bin/env python3
"""Retail disassembly for reconstruction work: every operand that a PIC i386 .so hides behind
ebx (GOT-relative data, strings, vtables, GOT slots) or the PLT is annotated with what it is.

usage: rdis.py <retail.so> (<name-regex> | 0xSTART-0xEND) [max_funcs]
  name-regex is tried on demangled and mangled names; a range dumps every function in it.
Annotations: call/jmp targets (local symbol or PLT import), [ebx+X] as string literal, symbol+off
(vtables, globals, statics, .rodata constants) or GOT slot -> imported/exported symbol, and
float constants loaded from .rodata.
"""
import bisect
import re
import struct
import subprocess
import sys

import capstone
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection


def demangle(names):
    names = list(names)
    out = subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names),
                         capture_output=True, text=True).stdout.split('\n')
    return dict(zip(names, out))


def main():
    path, sel = sys.argv[1], sys.argv[2]
    lim = int(sys.argv[3]) if len(sys.argv) > 3 else 50
    f = open(path, 'rb')
    e = ELFFile(f)
    syms = []
    for s in e.iter_sections():
        if isinstance(s, SymbolTableSection):
            for y in s.iter_symbols():
                if y['st_value'] and y.name and y['st_info']['type'] in ('STT_FUNC', 'STT_OBJECT', 'STT_NOTYPE'):
                    syms.append((y['st_value'], y['st_size'], y.name, y['st_info']['type']))
    dyn = e.get_section_by_name('.dynsym')
    dm = demangle({n for _, _, n, _ in syms} | {y.name for y in dyn.iter_symbols() if y.name})
    syms = sorted(set(syms))
    keys = [a for a, _, _, _ in syms]
    got = e.get_section_by_name('.got.plt')['sh_addr']
    secs = [(s['sh_addr'], s['sh_addr'] + s['sh_size'], s.name, s) for s in e.iter_sections() if s['sh_addr']]

    def sec_of(a):
        for lo, hi, n, s in secs:
            if lo <= a < hi:
                return n, s
        return None, None

    # GOT slots and PLT stubs
    slot = {}
    for s in e.iter_sections():
        if isinstance(s, RelocationSection):
            st = e.get_section(s['sh_link'])
            for r in s.iter_relocations():
                if r['r_info_sym']:
                    slot[r['r_offset']] = st.get_symbol(r['r_info_sym']).name
    plt = e.get_section_by_name('.plt')
    pltmap = {}
    if plt:
        cs0 = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        data = plt.data()
        for off in range(16, len(data), 16):
            ins = next(cs0.disasm(data[off:off + 6], plt['sh_addr'] + off), None)
            if ins is None:
                continue
            m = re.search(r'\[ebx \+ (0x[0-9a-f]+|\d+)\]', ins.op_str)
            if m:
                tgt = slot.get(got + int(m.group(1), 0))
                if tgt:
                    pltmap[plt['sh_addr'] + off] = tgt + '@plt'

    def where(a, funcs_only=False):
        if a in pltmap:
            return dm.get(pltmap[a][:-4], pltmap[a][:-4]) + '@plt'
        i = bisect.bisect_right(keys, a) - 1
        while i >= 0 and syms[i][0] <= a:
            v, sz, n, t = syms[i]
            if a < v + max(sz, 1) or (sz == 0 and a == v):
                if funcs_only and t != 'STT_FUNC':
                    return None
                return dm.get(n, n) + (f"+{a - v:#x}" if a != v else '')
            i -= 1
            if v + 0x10000 < a:
                break
        return None

    def data_note(a):
        if a in slot:
            return 'GOT[' + dm.get(slot[a], slot[a]) + ']'
        n, s = sec_of(a)
        if n == '.got':
            val, = struct.unpack('<I', s.data()[a - s['sh_addr']:a - s['sh_addr'] + 4])
            return 'GOT->' + (where(val) or hex(val))
        if n in ('.rodata',):
            raw = s.data()[a - s['sh_addr']:a - s['sh_addr'] + 120]
            st = raw.split(b'\0')[0]
            if st and all(32 <= c < 127 or c in (9, 10) for c in st):
                return repr(st.decode())
            if not st:
                return '"" (or data)'
            w = where(a)
            if w:
                return w
            if len(raw) >= 8:
                fl, = struct.unpack('<f', raw[:4])
                d, = struct.unpack('<d', raw[:8])
                return f'.rodata {fl:g}f / {d:g}'
        w = where(a)
        return w or (n or '?')

    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    m = re.fullmatch(r'0x([0-9a-f]+)-0x([0-9a-f]+)', sel)
    funcs = [(v, sz, n) for v, sz, n, t in syms if t == 'STT_FUNC' and sz]
    seen = set()
    if m:
        lo, hi = int(m.group(1), 16), int(m.group(2), 16)
        todo = [x for x in funcs if lo <= x[0] < hi]
    else:
        pat = re.compile(sel)
        todo = [x for x in funcs if pat.search(x[2]) or pat.search(dm.get(x[2], ''))][:lim]
    text = e.get_section_by_name('.text')
    for v, sz, n in todo:
        if v in seen:
            continue
        seen.add(v)
        code = text.data()[v - text['sh_addr']:v - text['sh_addr'] + sz]
        print(f"== {dm.get(n, n)}  [{n}] @{v:#x} size {sz}")
        for ins in cs.disasm(code, v):
            note = ''
            if ins.mnemonic.startswith(('call', 'j')) and ins.op_str.startswith('0x'):
                t = int(ins.op_str, 16)
                if not (v <= t < v + sz):
                    note = where(t) or ''
            else:
                mm = re.search(r'\[ebx(?: ([+-]) (0x[0-9a-f]+|\d+))?\]', ins.op_str)
                if mm and mm.group(1):
                    a = got + (1 if mm.group(1) == '+' else -1) * int(mm.group(2), 0)
                    note = data_note(a)
            print(f"  {ins.address:8x}  {ins.mnemonic:6} {ins.op_str}" + (f"   ; {note}" if note else ''))


if __name__ == '__main__':
    main()
