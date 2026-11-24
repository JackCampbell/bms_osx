#!/usr/bin/env python3
"""Which retail client classes (RTTI, layouts lane) have vtable slots pointing into a TU.

usage: classes.py <link> [...]        per TU: classes with their bases/size and the slots in the TU
       classes.py --class NAME        every vtable of a class: slot index, address, map name, owning TU
"""
import collections, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
RETAIL_JSON = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'
MANIFEST = os.path.join(HERE, '..', 'manifest-client', 'client.manifest.json')
MAP = '/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.map.r3g'


def load():
    d = json.load(open(RETAIL_JSON))['classes']
    m = json.load(open(MANIFEST))
    owner = {}
    for t in m['tus']:
        for f in t['functions']:
            owner[int(f[0], 16)] = t['link_index']
    names = {}
    for line in open(MAP):
        if line.startswith('#') or not line.strip():
            continue
        f = line.rstrip('\n').split('\t')
        names[int(f[0], 16)] = (f[1], float(f[3]) if len(f) > 3 and f[3] else 1.0)
    return d, m, owner, names


def demangle(xs):
    p = subprocess.run(['c++filt'], input='\n'.join(xs), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(xs)]


def main():
    d, m, owner, names = load()
    if sys.argv[1] in ('--class', '--brief'):
        brief = sys.argv[1] == '--brief'
        sys.path.insert(0, HERE)
        from tus import lane_links
        mine = {l for l, _ in lane_links()}
        for cls in sys.argv[2:]:
            c = d[cls]
            print(f"=== {cls} size={c.get('size')} bases={c.get('bases')}")
            for t in c['tables']:
                print(f"  -- table offset_to_top={t['offset_to_top']} ({len(t['addrs'])} slots)")
                addrs = [int(a, 16) if a.startswith('0x') else -1 for a in t['addrs']]
                dem = demangle([names.get(a, ('', 0))[0] for a in addrs])
                for i, (a, nm) in enumerate(zip(addrs, dem)):
                    if brief and t['offset_to_top'] != 0 and owner.get(a) not in mine:
                        continue
                    print(f"    {i:3d} +0x{4 * i:03x} 0x{a:06x} tu={owner.get(a, '-')!s:4} {names.get(a, ('', 0))[1]:.2f} {nm}")
        return
    links = [int(x) for x in sys.argv[1:]]
    tus = {t['link_index']: t for t in m['tus']}
    for link in links:
        t = tus[link]
        addrs = {int(f[0], 16) for f in t['functions']}
        hits = collections.defaultdict(list)
        for cls, c in d.items():
            for ti, tb in enumerate(c['tables']):
                for si, a in enumerate(tb['addrs']):
                    a = int(a, 16) if a.startswith('0x') else -1
                    if a in addrs:
                        hits[cls].append((ti, si, a))
        print(f"=== link {link}")
        for cls, h in sorted(hits.items(), key=lambda kv: -len(kv[1])):
            c = d[cls]
            ntab = len(c['tables'][0]['addrs']) if c['tables'] else 0
            print(f"  {cls:50} size={c.get('size')!s:6} slots0={ntab:4} in-TU={len(h):3} bases={[b[0] for b in c.get('bases', [])]}")
        per = collections.defaultdict(list)
        for cls, h in hits.items():
            for ti, si, a in h:
                per[a].append(f'{cls}[{ti}:{si}]')
        for a in sorted(addrs):
            if a in per:
                print(f"    0x{a:06x} {' '.join(per[a][:4])}{' ...' if len(per[a]) > 4 else ''}")


if __name__ == '__main__':
    main()
