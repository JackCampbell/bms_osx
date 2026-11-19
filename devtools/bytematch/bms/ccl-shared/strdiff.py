#!/usr/bin/env python3
"""String-constant diff per lane TU (bms-render-r2's strdiff idea, for client.so): strings that
retail's functions of a TU reference and that our object for the TU doesn't carry.

usage: strdiff.py [--tu SUBSTR] [--objdir DIR] [--min N]

Retail functions per TU come from the client manifest with tumatch.py's MOVED fixes. A reference
is a GOT-relative operand ([reg + disp], GOT + disp inside .rodata) of any instruction. A retail
string counts as ours when a .rodata* string of our TU object equals it or ends with it (the
linker merges suffixes). Each missing string is listed with the retail functions that read it.
"""
import argparse, bisect, collections, glob, json, os, sys
from elftools.elf.elffile import ELFFile
import capstone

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
            out.append((i, s))
        i = j + 1
    return out


def obj_strings(path):
    S = set()
    e = ELFFile(open(path, 'rb'))
    for sec in e.iter_sections():
        if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
            for _, s in cstrings(sec.data(), 1):
                S.add(s)
    return S


class Retail:
    def __init__(self, path):
        self.e = ELFFile(open(path, 'rb'))
        self.got = self.e.get_section_by_name('.got.plt')['sh_addr']
        ro = self.e.get_section_by_name('.rodata')
        self.ro_lo, self.ro = ro['sh_addr'], ro.data()
        self.text = self.e.get_section_by_name('.text')
        self.tdata = self.text.data()
        self.cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.cs.detail = True

    def string_at(self, va):
        o = va - self.ro_lo
        if not 0 <= o < len(self.ro):
            return None
        j = self.ro.find(b'\0', o)
        s = self.ro[o:j]
        return s if s and all(c in PR for c in s) else None

    def refs(self, addr, size):
        o = addr - self.text['sh_addr']
        out = []
        for ins in self.cs.disasm(self.tdata[o:o + size], addr):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base and op.mem.index == 0 and op.mem.disp:
                    s = self.string_at((self.got + op.mem.disp) & 0xffffffff)
                    if s:
                        out.append(s)
        return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tu', default='')
    ap.add_argument('--objdir', default=os.path.join(T.TREE, 'game', 'client', 'obj_ccls'))
    ap.add_argument('--min', type=int, default=2)
    a = ap.parse_args()
    R = Retail(T.RETAIL)
    NM = T.names()
    man = {t['link_index']: t for t in json.load(open(T.MANIFEST))['tus']}
    for link, (lo, hi) in T.MOVED.items():
        moved = [f for t in man.values() for f in t['functions'] if lo <= int(f[0], 16) < hi]
        for t in man.values():
            t['functions'] = [f for f in t['functions'] if not lo <= int(f[0], 16) < hi]
        man[link]['functions'] = sorted(moved + man[link]['functions'], key=lambda f: int(f[0], 16))
    total = 0
    for link, path in T.lane_tus():
        if a.tu not in path:
            continue
        obj = os.path.join(a.objdir, os.path.splitext(os.path.basename(path))[0] + '.o')
        if not os.path.exists(obj):
            print(f'{link:4} {os.path.basename(path)}: no object')
            continue
        try:
            ours = obj_strings(obj)
        except Exception as ex:
            print(f'{link:4} {os.path.basename(path)}: unreadable object ({ex})')
            continue
        tails = set()
        for s in ours:
            for k in range(len(s)):
                tails.add(s[k:])
        miss = collections.defaultdict(list)
        for addr_s, size, mname, conf, ev in man[link]['functions']:
            addr = int(addr_s, 16)
            for s in R.refs(addr, size):
                if len(s) >= a.min and s not in tails:
                    n = NM.get(addr, (mname, 0))[0] or ''
                    if (addr_s, n) not in miss[s]:
                        miss[s].append((addr_s, n))
        if miss:
            print(f'{link:4} {os.path.basename(path)}: {len(miss)} retail-only strings')
            names = T.demangle([n for v in miss.values() for _, n in v])
            it = iter(names)
            for s, fs in miss.items():
                where = ', '.join(f'{ad} {next(it)[:60]}' for ad, _ in fs)
                print(f'       {s.decode()[:70]!r:74} <- {where}')
            total += len(miss)
    print(f'TOTAL {total} retail-only strings')


if __name__ == '__main__':
    main()
