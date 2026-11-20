#!/usr/bin/env python3
"""Rank modules, objects and functions by unmatched RETAIL bytes (fnmatch_named.py's byte share
divides by our sizes, so a wrong tiny function or an absent one barely counts there).

usage: rank.py [--json out] [--top N] <label>=<retail.so>:<result.json>[:whole][:map=<mod>.lnx.map] ...

Stripped modules: pass the symbol survey's map (retail names then come only from it; the
'absent' column depends on how many in-span functions the map names).

For each object, its span is the retail address range of its named non-COMDAT ('.text') functions.
Retail functions inside a span that no object of ours emits by name count as "absent" for that
object (unwritten code, or code retail keeps out of line that we inline). With ':whole' the module
is all ours: retail functions outside every span are listed as "outside" (unwritten TUs, CRT,
third-party; check by name before counting them).
"""
import sys, os, json, argparse, collections, bisect
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'linux'))
from elftools.elf.elffile import ELFFile


def retail_funcs(path, mapfile=None):
    out = {}
    if mapfile:
        for line in open(mapfile):
            if line.startswith('#'):
                continue
            p = line.rstrip('\n').split('\t') if '\t' in line else line.split()
            if len(p) >= 3 and p[0].startswith('0x'):
                out.setdefault(int(p[0], 16), (p[1], int(p[2])))
    with open(path, 'rb') as f:
        e = ELFFile(f)
        for tn in ('.symtab', '.dynsym'):
            t = e.get_section_by_name(tn)
            if t is None:
                continue
            for s in t.iter_symbols():
                if s['st_info']['type'] == 'STT_FUNC' and s['st_size'] and s['st_shndx'] != 'SHN_UNDEF':
                    a = s['st_value']
                    if a not in out or (out[a][0].startswith('_GLOBAL') and not s.name.startswith('_GLOBAL')):
                        out[a] = (s.name, s['st_size'])
    return out


def rank(label, so, res, whole, top, mapfile=None):
    R = retail_funcs(so, mapfile)
    rows = json.load(open(res))
    st = {}
    spans = collections.defaultdict(lambda: [1 << 62, 0])
    for r in rows:
        if r['status'] == 'unnamed' or not r.get('retail'):
            continue
        a = int(r['retail'], 16)
        if a not in R:
            continue
        st[a] = (r['status'], r['obj'])
        if r.get('section') == '.text':
            sp = spans[r['obj']]
            sp[0] = min(sp[0], a)
            sp[1] = max(sp[1], a + R[a][1])
    ivs = sorted((lo, hi, o) for o, (lo, hi) in spans.items() if hi)
    los = [i[0] for i in ivs]
    per = collections.defaultdict(lambda: collections.Counter())
    fns = []
    tot = collections.Counter()
    outside = []
    for a, (name, size) in R.items():
        if a in st:
            s, o = st[a]
            tot['named'] += size
            per[o]['named'] += size
            if s == 'exact':
                tot['exact'] += size
                per[o]['exact'] += size
            else:
                tot['diff'] += size
                per[o]['diff'] += size
                fns.append((size, 'diff', o, name))
            continue
        i = bisect.bisect_right(los, a) - 1
        o = None
        while i >= 0 and i >= bisect.bisect_right(los, a) - 4:
            if ivs[i][0] <= a < ivs[i][1]:
                o = ivs[i][2]
                break
            i -= 1
        if o:
            tot['absent'] += size
            per[o]['absent'] += size
            fns.append((size, 'absent', o, name))
        elif whole:
            tot['outside'] += size
            outside.append((size, a, name))
    tot['unmatched'] = tot['diff'] + tot['absent']
    end = 0
    for lo, hi, o in ivs:
        lo = max(lo, end)
        if hi > lo:
            tot['span'] += hi - lo
            per[o]['span'] += hi - lo
            end = hi
    objs = sorted(((c['diff'] + c['absent'], o, c) for o, c in per.items()), key=lambda x: -x[0])
    fns.sort(key=lambda x: -x[0])
    outside.sort(key=lambda x: -x[0])
    return dict(label=label, tot=dict(tot),
                objs=[dict(obj=o, unmatched=u, **c) for u, o, c in objs if u][:top],
                fns=[dict(size=s, kind=k, obj=o, name=n) for s, k, o, n in fns[:top]],
                outside=[dict(size=s, addr=hex(a), name=n) for s, a, n in outside[:top]])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--json')
    ap.add_argument('--top', type=int, default=8)
    ap.add_argument('specs', nargs='+')
    a = ap.parse_args()
    out = []
    for sp in a.specs:
        label, rest = sp.split('=', 1)
        parts = rest.split(':')
        opts = parts[2:]
        mapfile = next((o[4:] for o in opts if o.startswith('map=')), None)
        out.append(rank(label, parts[0], parts[1], 'whole' in opts, a.top, mapfile))
    out.sort(key=lambda d: -d['tot']['unmatched'])
    print(f"{'module':28} {'retail named B':>14} {'exact B':>9} {'diff B':>8} {'absent B':>9} {'unmatched B':>11} "
          f"{'span B':>8} {'span-exact':>10} {'outside B':>9}")
    for d in out:
        t = d['tot']
        print(f"{d['label']:28} {t.get('named', 0):14} {t.get('exact', 0):9} {t.get('diff', 0):8} "
              f"{t.get('absent', 0):9} {t['unmatched']:11} {t.get('span', 0):8} "
              f"{t.get('span', 0) - t.get('exact', 0):10} {t.get('outside', 0):9}")
    for d in out:
        if not d['tot']['unmatched'] and not d['outside']:
            continue
        print(f"\n== {d['label']}")
        for o in d['objs']:
            print(f"   obj {o['obj']:36} unmatched {o['unmatched']:7}  (diff {o.get('diff', 0)}, absent {o.get('absent', 0)}, "
                  f"span {o.get('span', 0)}, span-exact {o.get('span', 0) - o.get('exact', 0)})")
        for f in d['fns']:
            print(f"   {f['size']:7} {f['kind']:6} {f['obj']:28} {f['name'][:90]}")
        for f in d['outside']:
            print(f"   {f['size']:7} outside {f['addr']:10} {f['name'][:90]}")
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
