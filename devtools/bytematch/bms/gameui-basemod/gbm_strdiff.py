#!/usr/bin/env python3
"""String-constant diff for the 11 BaseModUI TUs in GameUI.so (0x1f4e50-0x21ae90), after
bms-ccl-world-b/strdiff.py and bms-engine-r3/strdiff.py.

usage: gbm_strdiff.py [--obj DIR] [--min N] [--consts] [TU-substring ...]
"""
import argparse
import collections
import os
import struct
import subprocess
import sys

import capstone
from elftools.elf.elffile import ELFFile

SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bin/GameUI.so'
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/GameUI.lnx.map.r3f'
INDEX = '/Volumes/Storage/sco/bms-survey/gameui-basemod-scratch/index.txt'
TUS = [
    (0x1f4e50, 'BlackMesaBaseFrame'),
    (0x1f6d90, 'BlackMesaBasePanel'),
    (0x1fb560, 'DropDownMenu'),
    (0x1fcb50, 'FlyoutMenu'),
    (0x1ff500, 'GenericConfirmation'),
    (0x200490, 'GenericPanelList'),
    (0x204d80, 'HybridButton'),
    (0x207440, 'LoadSaveGame'),
    (0x20bda0, 'MainMenu'),
    (0x20c4e0, 'NewGame'),
    (0x20f220, 'Options'),
    (0x21ae90, None),
]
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
        end = self.ro.find(b'\0', o)
        if end < 0:
            return None
        s = self.ro[o:end]
        return s if s and all(c in PR for c in s) else None

    def refs(self, addr, size, consts=None):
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


def demangle(names):
    if not names:
        return []
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    tree = os.path.abspath(os.path.join(here, '..', '..', '..', '..'))
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(tree, 'gameui', 'obj_gbm1'))
    ap.add_argument('--min', type=int, default=2)
    ap.add_argument('--consts', action='store_true')
    ap.add_argument('tus', nargs='*')
    a = ap.parse_args()

    R = Retail(SO)
    names = {}
    for line in open(MAP):
        if line.startswith('#'):
            continue
        f = line.rstrip('\n').split('\t')
        if len(f) >= 3 and f[0].startswith('0x'):
            names.setdefault(int(f[0], 16), f[1])
    funcs = []
    for line in open(INDEX):
        f = line.split()
        if len(f) >= 2 and f[0].startswith('0x'):
            funcs.append((int(f[0], 16), int(f[1])))

    tot = collections.Counter()
    for (lo, name), (hi, _) in zip(TUS, TUS[1:]):
        if a.tus and not any(s.lower() in name.lower() for s in a.tus):
            continue
        obj = os.path.join(a.obj, name + '.o')
        if not os.path.exists(obj):
            print(f'{name:22s}: no object at {obj}')
            continue
        ours, words = obj_strings(obj, 1)
        tails = {s[k:] for s in ours for k in range(len(s))}
        miss = collections.defaultdict(list)
        cmiss = collections.defaultdict(list)
        for addr, size in funcs:
            if not (lo <= addr < hi):
                continue
            consts = []
            for s in R.refs(addr, size, consts if a.consts else None):
                if len(s) >= a.min and s not in tails and addr not in miss[s]:
                    miss[s].append(addr)
            for w in consts:
                if w not in words and addr not in cmiss[w]:
                    cmiss[w].append(addr)
        extra = sorted(s for s in ours if len(s) >= a.min and not R.has(s))
        tot.update(miss=len(miss), extra=len(extra), cmiss=len(cmiss))
        print(f'{name:22s}: {len(miss)} retail-only, {len(extra)} ours-only'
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
