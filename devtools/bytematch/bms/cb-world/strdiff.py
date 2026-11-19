#!/usr/bin/env python3
"""String-constant diff over the lane's TUs (after bms-render-r2's strdiff.py and bms-server-r2's strdiff_srv.py).

usage: strdiff.py [--obj DIR] [--min N] [--json OUT] [TU-substring ...]
For every lane TU (tumatch.py's list, manifest corrections applied) the retail functions' GOT-relative
operands that point into .rodata are read as C strings (so tail-merged strings count by the part the code
reads). A string is missing when it isn't the tail of any .rodata string in our object for that TU.
Each missing string is printed with the retail functions that read it and whether its text occurs anywhere
in the lane's sources (src: yes means it's written but compiled elsewhere or under another condition).
"""
import argparse
import json
import os
import re
import sys

import capstone
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'server'))
from tumatch import RETAIL, MANIFEST, LANE_LIST, MOVES, MOVED_OUT  # noqa: E402
from rdis import Image, demangle  # noqa: E402

PR = set(range(32, 127)) | {9, 10, 13}
SCRATCH = '/Volumes/Storage/sco/bms-survey/cb-world-r2-scratch'


def obj_strings(path):
    out = set()
    e = ELFFile(open(path, 'rb'))
    for sec in e.iter_sections():
        if sec.name.startswith('.rodata') and sec['sh_type'] == 'SHT_PROGBITS':
            for s in sec.data().split(b'\0'):
                if s:
                    out.add(s)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--obj', default=os.path.join(TREE, 'game', 'server', 'obj_cbw'))
    ap.add_argument('--min', type=int, default=3)
    ap.add_argument('--json')
    ap.add_argument('--range', action='store_true',
                    help='also list unreferenced strings inside the .rodata run the TU\'s references fall in')
    ap.add_argument('--no-tables', dest='tables', action='store_false',
                    help='skip strings reached through a data object (pointer tables)')
    ap.add_argument('tus', nargs='*')
    a = ap.parse_args()
    d = json.load(open(MANIFEST))
    lane = [l.strip() for l in open(LANE_LIST) if l.strip() and l.strip() not in MOVED_OUT]
    byfile = {t['file']: t for t in d['tus']}
    for src, dst, lo, hi in MOVES:
        moved = [r for r in byfile[src]['functions'] if lo <= r[0] < hi]
        byfile[src]['functions'] = [r for r in byfile[src]['functions'] if not lo <= r[0] < hi]
        byfile[dst]['functions'] = sorted(byfile[dst]['functions'] + moved, key=lambda r: r[0])
    tus = [byfile[f] for f in lane if f in byfile]
    if a.tus:
        tus = [t for t in tus if any(s in t['file'] for s in a.tus)]
    srcs = ''.join(open(os.path.join(TREE, f), encoding='latin-1').read() for f in lane
                   if os.path.exists(os.path.join(TREE, f)))
    img = Image(RETAIL)
    ro_base, ro = img.data['.rodata']
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    rx = re.compile(r'\[e[a-z]{2} ([+-]) (0x[0-9a-f]+)\]')

    def cstr(t):
        o = t - ro_base
        if not 0 <= o < len(ro):
            return None
        s = ro[o:ro.find(b'\0', o)]
        return s if len(s) >= a.min and all(c in PR for c in s) else None

    # data objects with sizes, for one level of pointer indirection: string tables like
    # `const char *names[] = { ... }` that the code addresses directly
    dsec = [(img.data[n][0], img.data[n][1]) for n in img.data if n.startswith('.data')]
    dobjs = sorted((addr, v[1]) for addr, v in img.syms.items() if v[2] == 'STT_OBJECT' and v[1])
    import bisect
    dstarts = [o[0] for o in dobjs]

    def word(t):
        for b, buf in dsec:
            if b <= t <= b + len(buf) - 4:
                return int.from_bytes(buf[t - b:t - b + 4], 'little')
        return None

    def table_strings(t):
        """Strings of the pure string-pointer array (two or more strings) the code addresses directly at t."""
        k = bisect.bisect_right(dstarts, t) - 1
        if k < 0 or not dobjs[k][0] <= t < dobjs[k][0] + dobjs[k][1]:
            return []
        lo, n = dobjs[k]
        out = []
        for p in range(lo, lo + n - 3, 4):
            v = word(p)
            if not v:
                continue
            s = cstr(v)
            if s is None:
                return []           # only pure string-pointer arrays
            out.append(s)
        return out if len(out) >= 2 else []

    rmap = {}

    def readers(t):
        """Retail functions (start addresses) whose code reads any part of the string containing t."""
        if not rmap:
            cache = os.path.join(SCRATCH, 'rodata-readers.json')
            if os.path.exists(cache):
                rmap.update({int(k): set(v) for k, v in json.load(open(cache)).items()})
            else:
                for addr, size in sorted({(f[1], f[2]) for f in img.funcs}):
                    code = img.bytes_at(addr, size)
                    for i in cs.disasm(code or b'', addr):
                        for mm in rx.finditer(i.op_str):
                            r = (img.got + int(mm.group(2), 16) * (1 if mm.group(1) == '+' else -1)) & 0xffffffff
                            if ro_base <= r < ro_base + len(ro):
                                o = r - ro_base
                                while o > 0 and ro[o - 1] != 0:
                                    o -= 1
                                rmap.setdefault(ro_base + o, set()).add(addr)
                json.dump({k: sorted(v) for k, v in rmap.items()}, open(cache, 'w'))
        return rmap.get(t, set())

    lt = set()

    def lane_tails():
        """Every string (and tail) in any lane object: a run can cross into a neighbouring lane object."""
        if not lt:
            for f in lane:
                o = os.path.join(a.obj, os.path.splitext(os.path.basename(f))[0] + '.o')
                if os.path.exists(o) and os.path.getsize(o):
                    for s in obj_strings(o):
                        lt.update(s[k:] for k in range(len(s)))
        return lt

    total = written = 0
    seen = [0, 0]
    out = []
    for tu in tus:
        base = os.path.splitext(os.path.basename(tu['file']))[0] + '.o'
        obj = os.path.join(a.obj, base)
        if not os.path.exists(obj) or not os.path.getsize(obj):
            print(f'== {tu["file"]}: no object')
            continue
        tails = set()
        for s in obj_strings(obj):
            for k in range(len(s)):
                tails.add(s[k:])
        miss = {}
        refs = []
        for fn in tu['functions']:
            addr, size, name = fn[0], fn[2], fn[6]
            code = img.bytes_at(addr, size)
            if not code:
                continue
            for i in cs.disasm(code, addr):
                mn = i.mnemonic
                if mn.startswith(('f', 'cvt')) or mn.endswith(('ss', 'sd', 'ps', 'pd')):
                    continue
                for mm in rx.finditer(i.op_str):
                    t = (img.got + int(mm.group(2), 16) * (1 if mm.group(1) == '+' else -1)) & 0xffffffff
                    s = cstr(t)
                    if s is not None:
                        seen[0] += 1
                        refs.append(t)
                        if s not in tails:
                            miss.setdefault(s, set()).add(name)
                        continue
                    if a.tables:
                        for s in table_strings(t):
                            seen[1] += 1
                            if s not in tails:
                                miss.setdefault(s, set()).add(name + ' [table]')
        if a.range and refs:
            # the object's merged strings sit together in .rodata: take the densest run of the TU's
            # references (gaps under 2 KB) and list every string in it
            refs.sort()
            runs, cur = [], [refs[0]]
            for r in refs[1:]:
                if r - cur[-1] > 2048:
                    runs.append(cur)
                    cur = []
                cur.append(r)
            runs.append(cur)
            run = max(runs, key=len)
            o, end = run[0] - ro_base, run[-1] - ro_base
            while o > 0 and ro[o - 1] != 0:
                o -= 1
            mine = {fn[0] for fn in tu['functions']}
            while o <= end:
                e = ro.find(b'\0', o)
                s = ro[o:e]
                if (len(s) >= a.min and all(c in PR for c in s) and s not in tails and s not in miss
                        and not readers(ro_base + o) - mine and s not in lane_tails()):
                    miss[s] = {f'[in .rodata run {run[0]:#x}..{run[-1]:#x}, read by no code]'}
                o = e + 1
        if not miss:
            continue
        dm = demangle(sorted({n for v in miss.values() for n in v}))
        print(f'== {tu["file"]}: {len(miss)} strings')
        rows = []
        for s, fns in sorted(miss.items(), key=lambda kv: sorted(kv[1])[0]):
            txt = s.decode('latin-1')
            esc = txt.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n').replace('\t', '\\t')
            insrc = esc in srcs or txt in srcs
            written += insrc
            print(f'  {txt[:120]!r}{"   (src: yes)" if insrc else ""}')
            for n in sorted(fns):
                print(f'      {dm.get(n, n)[:110]}')
            rows.append(dict(s=txt, src=insrc, fns=sorted(dm.get(n, n) for n in fns)))
        out.append(dict(file=tu['file'], miss=rows))
        total += len(miss)
    print(f'{seen[0]} direct and {seen[1]} table string references checked')
    print(f'total {total} retail-only strings in {len(out)} TUs ({written} of them occur in lane sources)')
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
