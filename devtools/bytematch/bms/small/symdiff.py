#!/usr/bin/env python3
"""Align the address-ordered function symbols (name, size) of our linked module with retail's.

usage: symdiff.py <ours.so> <retail.so> [--all] [--sec .text]

Prints only the differences of a difflib alignment of the two (name, size) sequences: functions
only in retail, only in ours, and same-named functions whose size differs, with retail address
and a running byte offset (ours minus retail) at that point, so the first shift and what causes
each later one can be read off. GCC clone suffixes (.part.N, .constprop.N, .isra.N) are
normalised for the alignment. Symbols with the same address are collapsed to the first.
"""
import argparse, difflib, re, subprocess

NM = '/opt/homebrew/opt/llvm/bin/llvm-nm'
CLONE = re.compile(r'\.(part|constprop|isra|cold)\.\d+')


def syms(path):
    out, seen = [], set()
    for l in subprocess.run([NM, '-n', '-S', '--defined-only', path], capture_output=True, text=True).stdout.splitlines():
        p = l.split()
        if len(p) != 4 or p[2] not in 'tTwW' or p[3].startswith('.L'):
            continue
        a = int(p[0], 16)
        if a in seen:
            continue
        seen.add(a)
        out.append((a, int(p[1], 16), p[3]))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ours'); ap.add_argument('retail'); ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    o, r = syms(a.ours), syms(a.retail)
    ko = [(CLONE.sub('', n), s) for _, s, n in o]
    kr = [(CLONE.sub('', n), s) for _, s, n in r]
    sm = difflib.SequenceMatcher(None, [k[0] for k in ko], [k[0] for k in kr], autojunk=False)
    dem = {}
    names = sorted({n for _, _, n in o} | {n for _, _, n in r})
    for n, d in zip(names, subprocess.run(['/opt/homebrew/opt/llvm/bin/llvm-cxxfilt'], input='\n'.join(names),
                                          capture_output=True, text=True).stdout.splitlines()):
        dem[n] = d
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for i, j in zip(range(i1, i2), range(j1, j2)):
                if o[i][1] != r[j][1] or (a.all and o[i][0] != r[j][0]):
                    print(f"size  r{r[j][0]:08x} off{o[i][0]-r[j][0]:+6d}  {o[i][1]:6d} vs {r[j][1]:6d}  {dem[r[j][2]][:110]}")
            continue
        for j in range(j1, j2):
            print(f"-ret  r{r[j][0]:08x}            {r[j][1]:6d}  {dem[r[j][2]][:110]}")
        for i in range(i1, i2):
            print(f"+our  o{o[i][0]:08x}            {o[i][1]:6d}  {dem[o[i][2]][:110]}")
    print(f"# functions ours {len(o)} retail {len(r)}; ours .text end {o[-1][0]+o[-1][1]:#x} retail {r[-1][0]+r[-1][1]:#x}")


main()
