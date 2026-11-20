#!/usr/bin/env python3
"""String-constant diff per server TU (after bms-render-r2's strdiff.py): strings that retail's functions
in a TU reference and that our object for the TU doesn't carry.

usage: strdiff_srv.py [--tu REGEX] [--crowbar] [--min N] [--keep-source] <obj dir> [...]
  Retail functions per TU come from manifest-server; references are %reg-relative GOT displacements
  into .rodata (the C string at the target, so tail-merged strings count by the part the code reads).
  A string counts as ours if it ends one of the .rodata strings in our object for that TU (first obj
  dir that has the object wins, so list the newest dirs first). Strings whose text appears in the
  TU's current source file are dropped (the object is older than the source) unless --keep-source.
  Default TUs: game/server and game/shared minus the Crowbar lists (--crowbar includes them).
"""
import argparse, bisect, glob, json, os, re, sys

import capstone
from elftools.elf.elffile import ELFFile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'server'))
from rdis import Image, SO, demangle

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(os.path.join(HERE, '../../../..'))
MANIFEST = os.path.join(HERE, '../manifest-server/server.manifest.json')
PR = set(range(32, 127)) | {9, 10, 13}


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
    ap.add_argument('objdirs', nargs='+')
    ap.add_argument('--tu')
    ap.add_argument('--crowbar', action='store_true')
    ap.add_argument('--min', type=int, default=3)
    ap.add_argument('--keep-source', action='store_true')
    a = ap.parse_args()

    crowbar = set()
    for f in glob.glob('/Volumes/Storage/sco/bms-survey/briefs/crowbar-server-*.txt'):
        crowbar |= {l.strip() for l in open(f) if l.strip()}
    m = json.load(open(MANIFEST))
    img = Image(SO)
    ro_base, ro = img.data['.rodata']
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    rx = re.compile(r'\[e[a-z]{2} ([+-]) (0x[0-9a-f]+)\]')

    def cstr(t):
        o = t - ro_base
        if not 0 <= o < len(ro):
            return None
        end = ro.find(b'\0', o)
        s = ro[o:end]
        if len(s) >= a.min and all(c in PR for c in s):
            return s
        return None

    total = 0
    for tu in m['tus']:
        f = tu['file']
        if not f.startswith(('game/server/', 'game/shared/')):
            continue
        if f in crowbar and not a.crowbar:
            continue
        if a.tu and not re.search(a.tu, f):
            continue
        base = os.path.splitext(tu['basename'])[0] + '.o'
        obj = next((os.path.join(d, base) for d in a.objdirs if os.path.exists(os.path.join(d, base))), None)
        if obj is None:
            continue
        ours = obj_strings(obj)
        tails = set()
        for s in ours:
            for k in range(len(s)):
                tails.add(s[k:])
        src = ''
        if not a.keep_source and os.path.exists(os.path.join(SRC, f)):
            src = open(os.path.join(SRC, f), encoding='latin-1').read()
        miss = {}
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
                    if s is None or s in tails:
                        continue
                    txt = s.decode('latin-1')
                    esc = txt.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n').replace('\t', '\\t')
                    if src and (esc in src or txt in src):
                        continue
                    miss.setdefault(s, set()).add(name)
        if not miss:
            continue
        names = sorted({n for v in miss.values() for n in v})
        dm = demangle(names)
        print(f'== {f} ({os.path.relpath(obj, SRC)}): {len(miss)} strings')
        for s, fns in sorted(miss.items(), key=lambda kv: sorted(kv[1])[0]):
            print(f'  {s.decode("latin-1")[:120]!r}')
            for n in sorted(fns):
                print(f'      {dm.get(n, n)[:110]}')
        total += len(miss)
    print(f'total {total} retail-only strings', file=sys.stderr)


if __name__ == '__main__':
    main()
