#!/usr/bin/env python3
"""Pair retail stdshader_dx9 static initializers with our TUs by their combo registrations.

Each TU's initializer registers one ShaderComboSemantics_t per included fxctmp9 header, in include
order. This compares the retail sequence (initscan.py --json) with the .inc includes of every
stdshaders .cpp and prints fix-file lines for initializers the map leaves unnamed or misnames,
plus near pairs (same includes in another order, or one missing/extra header).

usage: initnames.py <initscan.json> [--map merged.map] [--src materialsystem/stdshaders]
"""
import os, re, sys, glob, json, argparse, difflib

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.abspath(os.path.join(HERE, '../../../..'))
INC_RX = re.compile(r'^\s*#\s*include\s+"([^"]+)\.inc"', re.M)


def our_tus(src):
    out = {}
    for p in sorted(glob.glob(os.path.join(src, '*.cpp'))):
        txt = open(p, encoding='latin-1').read()
        incs = [i.lower() for i in INC_RX.findall(txt)]
        if incs:
            out[os.path.basename(p)] = incs
    return out


def load_map(path):
    m = {}
    for line in open(path):
        p = line.split()
        if len(p) >= 2 and p[0].startswith('0x'):
            m[int(p[0], 16)] = p[1]
    return m


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('init')
    ap.add_argument('--map')
    ap.add_argument('--src', default=os.path.join(SRC, 'materialsystem/stdshaders'))
    a = ap.parse_args()
    mp = load_map(a.map) if a.map else {}
    ours = our_tus(a.src)
    by_seq = {}
    for tu, incs in ours.items():
        by_seq.setdefault(tuple(incs), []).append(tu)
    for r in json.load(open(a.init)):
        seq = tuple(e[1].lower() for e in r['events'] if e[0] == 'combo')
        if not seq:
            continue
        want = mp.get(r['addr'], r['name'])
        tus = by_seq.get(seq)
        if tus and len(tus) == 1:
            name = '_GLOBAL__sub_I_' + tus[0]
            if want != name:
                print(f"0x{r['addr']:x} {name}" + (f"    # map: {want}" if want else ''))
            continue
        if tus:
            print(f"# 0x{r['addr']:x} ambiguous {tus}")
            continue
        best = max(ours.items(), key=lambda kv: difflib.SequenceMatcher(None, kv[1], seq).ratio())
        ratio = difflib.SequenceMatcher(None, best[1], seq).ratio()
        if ratio >= 0.6:
            miss = [s for s in seq if s not in best[1]]
            extra = [s for s in best[1] if s not in seq]
            print(f"# 0x{r['addr']:x} near {best[0]} ({ratio:.2f}) map={want} missing={miss} extra={extra}"
                  + (' order' if not miss and not extra else ''))
        else:
            print(f"# 0x{r['addr']:x} none map={want} retail={list(seq)}")


if __name__ == '__main__':
    main()
