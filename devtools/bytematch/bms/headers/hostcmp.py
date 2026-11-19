#!/usr/bin/env python3
"""Which scout image's `as` matches retail's branch encodings, per TU (hostas.sh output).

usage: hostcmp.py [--json OUT] <retail.so[=map]> <dir> [<dir> ...]
For every <b>.a64.o / <b>.i386.o pair in the dirs, lists the functions whose bytes differ
between the two assemblers and classifies each against retail (jscan.py normalisation):
  a64     the amd64-host object has retail's code including branch sizes, the i386 one doesn't
  i386    the reverse
  neither both differ from retail only in branch sizes, neither has retail's
  other   the function's code differs from retail beyond branch sizes (no evidence)
  unnamed the function isn't in the retail symbols/map
A row is "clean" for a host when every function before it in its section (a COMDAT function has
its section to itself) matches retail including branch sizes in that host's object, so the earlier
code that drives relaxation is retail's and only the assembler differs. "span" is the weaker check
for stripped modules: the function sits at the same distance from the section's first function as
in retail (same total size of the earlier code).
"""
import glob
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from jscan import load, norm  # noqa: E402
from elftools.elf.elffile import ELFFile  # noqa: E402


def layout(path):
    """{name: (section index, offset, section name)} for the functions of an object."""
    f = ELFFile(open(path, 'rb'))
    out = {}
    for s in f.get_section_by_name('.symtab').iter_symbols():
        if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and isinstance(s['st_shndx'], int):
            out.setdefault(s.name, (s['st_shndx'], s['st_value'], f.get_section(s['st_shndx']).name))
    return out


def clean(name, funcs, lay, retail):
    sec, off, _ = lay[name]
    for n, (s2, o2, _) in lay.items():
        if s2 == sec and o2 < off:
            if n not in retail or key(norm(funcs[n])) != key(norm(retail[n])):
                return False
    return True


def addrs(spec):
    """{name: address} of the retail functions (symbol table or map)."""
    path, _, mapf = spec.partition('=')
    out = {}
    if mapf:
        for l in open(mapf):
            p = l.split()
            if len(p) >= 3 and not l.startswith('#'):
                out.setdefault(p[1], int(p[0], 16))
        return out
    f = ELFFile(open(path, 'rb'))
    for s in (f.get_section_by_name('.symtab') or f.get_section_by_name('.dynsym')).iter_symbols():
        if s['st_info']['type'] == 'STT_FUNC' and s['st_size']:
            out.setdefault(s.name, s['st_value'])
    return out


def span(name, lay, raddr):
    sec, off, _ = lay[name]
    first = [n for n, v in lay.items() if v[0] == sec and v[1] == 0]
    for g in first:
        if g in raddr and name in raddr:
            return raddr[name] - raddr[g] == off
    return False


def key(seq, sizes=True):
    return [(k, s if sizes else None) for k, s, _ in seq]


def main():
    args = sys.argv[1:]
    jout = None
    if '--json' in args:
        i = args.index('--json')
        jout = args[i + 1]
        del args[i:i + 2]
    retail = load(args[0])
    raddr = addrs(args[0])
    total = {'tus': 0, 'tus_differ': 0, 'funcs': 0, 'differ': 0,
             'a64': 0, 'i386': 0, 'neither': 0, 'other': 0, 'unnamed': 0, 'clean_a64': 0, 'clean_i386': 0}
    rows = []
    for d in args[1:]:
        for a in sorted(glob.glob(os.path.join(d, '*.a64.o'))):
            b = a[:-6]
            i = b + '.i386.o'
            if not os.path.exists(i):
                continue
            total['tus'] += 1
            A, I = load(a), load(i)
            total['funcs'] += len(A)
            diff = [n for n in A if n in I and A[n] != I[n]]
            if not diff and open(a, 'rb').read() == open(i, 'rb').read():
                continue
            total['tus_differ'] += 1
            la, li = layout(a), layout(i)
            for n in diff:
                total['differ'] += 1
                if n not in retail:
                    c = 'unnamed'
                else:
                    r, sa, si = norm(retail[n]), norm(A[n]), norm(I[n])
                    kr = key(r)
                    if key(sa) == kr:
                        c = 'a64'
                    elif key(si) == kr:
                        c = 'i386'
                    elif key(sa, False) == key(r, False) or key(si, False) == key(r, False):
                        c = 'neither'
                    else:
                        c = 'other'
                total[c] += 1
                ca = clean(n, A, la, retail) if n in retail else False
                ci = clean(n, I, li, retail) if n in retail else False
                cl = 'clean-both' if ca and ci else 'clean-a64' if ca else 'clean-i386' if ci else '-'
                if cl == '-':
                    sa_, si_ = span(n, la, raddr), span(n, li, raddr)
                    cl = 'span-both' if sa_ and si_ else 'span-a64' if sa_ else 'span-i386' if si_ else '-'
                if c in ('a64', 'i386') and (ca if c == 'a64' else ci):
                    total['clean_' + c] += 1
                rows.append((os.path.basename(b), n, c, len(A[n]), len(I[n]), len(retail.get(n, b'')), cl,
                             'text' if la[n][2] == '.text' else 'comdat'))
    for r in rows:
        print('%-26s %-7s a64 %5d i386 %5d retail %5d %-10s %-6s %s' % (r[0], r[2], r[3], r[4], r[5], r[6], r[7], r[1]))
    print('TUs %(tus)d (assemblers differ in %(tus_differ)d), functions %(funcs)d, differing %(differ)d: '
          'a64 %(a64)d, i386 %(i386)d, neither %(neither)d, other %(other)d, unnamed %(unnamed)d; '
          'clean wins a64 %(clean_a64)d, i386 %(clean_i386)d' % total)
    if jout:
        json.dump({'total': total, 'rows': rows}, open(jout, 'w'), indent=0)


if __name__ == '__main__':
    main()
