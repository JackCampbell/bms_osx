#!/usr/bin/env python3
"""String-constant diff per lane TU (bms-render-r2's idea; bms-ccl-world-b's strdiff.py on this lane's
tumatch sets, EXCLUDE and objects).

usage: strdiff.py [--obj DIR] [--set brief|weapons|hud|all] [--min N] [--consts] [TU-substring ...]

retail-only  strings that retail's functions of the TU read through a GOT-relative operand and that our
             object doesn't carry (equal or as a suffix, since the linker merges suffixes): code
             retail has inside functions we may already have
ours-only    strings in our object's .rodata* that occur nowhere in retail's .rodata (as a
             NUL-terminated run): wrong literals, or code retail doesn't have
--consts     4-byte aligned non-string .rodata values the TU's retail functions read GOT-relative that
             appear nowhere in our object's .rodata* (float constants of code we lack; 8/16-byte
             constants are compared by their first word)
"""
import argparse
import collections
import json
import os
import struct
import subprocess
import sys

import capstone
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import tumatch as T  # noqa: E402

PR = set(range(32, 127)) | {9, 10, 13}


def cstrings(data, minlen):
    out, i = [], 0
    while i < len(data):
        j = data.find(b'\0', i)
        if j < 0:
            break
        s = data[i:j]
        if len(s) >= minlen and all(c in PR for c in s):
            out.append(s)
        i = j + 1
    return out


def obj_strings(path, minlen):
    """(strings, 4-byte aligned words) of the object's .rodata* sections."""
    S, W = set(), set()
    with open(path, 'rb') as f:
        for sec in ELFFile(f).iter_sections():
            if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
                d = sec.data()
                S.update(cstrings(d, minlen))
                W.update(d[k:k + 4] for k in range(0, len(d) - 3, 4))
    return S, W


def word_text(w):
    f = struct.unpack('<f', w)[0]
    return f'{f:.9g}f / {w.hex()}'


class Retail:
    def __init__(self, path):
        self.f = open(path, 'rb')
        e = ELFFile(self.f)
        self.got = e.get_section_by_name('.got.plt')['sh_addr']
        ro = e.get_section_by_name('.rodata')
        self.ro_lo, self.ro = ro['sh_addr'], ro.data()
        text = e.get_section_by_name('.text')
        self.t_lo, self.tdata = text['sh_addr'], text.data()
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.cs.detail = True

    def string_at(self, va):
        o = va - self.ro_lo
        if not 0 <= o < len(self.ro):
            return None
        s = self.ro[o:self.ro.find(b'\0', o)]
        return s if s and all(c in PR for c in s) else None

    def refs(self, addr, size, consts=None):
        """Strings the function reads GOT-relative; with consts (a list), also appends the 4-byte .rodata
        values it reads that aren't strings."""
        o = addr - self.t_lo
        out = []
        for ins in self.cs.disasm(self.tdata[o:o + size], addr):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base and op.mem.index == 0 and op.mem.disp:
                    va = (self.got + op.mem.disp) & 0xffffffff
                    s = self.string_at(va)
                    if s:
                        out.append(s)
                    elif consts is not None and 0 <= va - self.ro_lo <= len(self.ro) - 4 and not va & 3:
                        consts.append(self.ro[va - self.ro_lo:va - self.ro_lo + 4])
        return out

    def has(self, s):
        return s + b'\0' in self.ro


def manifest():
    bylink = {int(t['link_index']): t for t in json.load(open(T.MANIFEST))['tus']}
    for t in bylink.values():
        t['functions'] = [f for f in t['functions'] if int(f[0], 16) not in T.EXCLUDE]
    return bylink


OBJECTS = {200: 'hl2_clientmode.o', 302: 'hud_itempickup.o', 517: 'hud_chat.o'}


def tu_object(objdir, link, path):
    """Our object of the TU: the source's basename, else the link's init_NNNN stub."""
    if link in OBJECTS:
        return os.path.join(objdir, OBJECTS[link])
    o = os.path.join(objdir, os.path.splitext(os.path.basename(path))[0] + '.o')
    if os.path.exists(o):
        return o
    stub = [f for f in os.listdir(objdir) if f.startswith(f'init_{link:04d}_') and f.endswith('.o')]
    return os.path.join(objdir, stub[0]) if stub else o


def demangle(names):
    if not names:
        return []
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(T.TREE, 'game', 'client', 'obj_ccl'))
    ap.add_argument('--set', choices=['brief', 'weapons', 'hud', 'all'], default='all')
    ap.add_argument('--min', type=int, default=2)
    ap.add_argument('--consts', action='store_true',
                    help='also list 4-byte .rodata values (float constants) retail reads that our object lacks')
    ap.add_argument('tus', nargs='*')
    a = ap.parse_args()
    R = Retail(T.RETAIL)
    names = {ad: n for ad, (n, _) in T.names().items()}
    bylink = manifest()
    tot = collections.Counter()
    for link, path in T.lane_tus(a.set):
        if a.tus and not any(s in path for s in a.tus):
            continue
        obj = tu_object(a.obj, link, path)
        if not os.path.exists(obj):
            print(f'{link:4} {path}: no object')
            continue
        try:
            ours, words = obj_strings(obj, 1)
        except Exception as ex:
            print(f'{link:4} {path}: unreadable object ({ex})')
            continue
        tails = {s[k:] for s in ours for k in range(len(s))}
        miss = collections.defaultdict(list)
        cmiss = collections.defaultdict(list)
        for f in bylink[link]['functions']:
            addr, size = int(f[0], 16), f[1]
            consts = []
            for s in R.refs(addr, size, consts if a.consts else None):
                if len(s) >= a.min and s not in tails and addr not in miss[s]:
                    miss[s].append(addr)
            for w in consts:
                if w not in words and addr not in cmiss[w]:
                    cmiss[w].append(addr)
        extra = sorted(s for s in ours if len(s) >= a.min and not R.has(s))
        tot.update(miss=len(miss), extra=len(extra), cmiss=len(cmiss))
        print(f'{link:4} {path}: {len(miss)} retail-only, {len(extra)} ours-only'
              + (f', {len(cmiss)} retail-only constants' if a.consts else ''))
        fnames = demangle([names.get(ad, '') for v in list(miss.values()) + list(cmiss.values()) for ad in v])
        it = iter(fnames)
        for s, ads in miss.items():
            where = ', '.join(f'{ad:#x} {next(it)[:60]}' for ad in ads)
            print(f'    retail {s.decode("latin-1")[:80]!r:84} <- {where}')
        for w, ads in cmiss.items():
            where = ', '.join(f'{ad:#x} {next(it)[:60]}' for ad in ads)
            print(f'    const  {word_text(w):84} <- {where}')
        for s in extra:
            print(f'    ours   {s.decode("latin-1")[:80]!r}')
    print(f'TOTAL {tot["miss"]} retail-only, {tot["extra"]} ours-only strings'
          + (f', {tot["cmiss"]} retail-only constants' if a.consts else ''))


if __name__ == '__main__':
    main()
