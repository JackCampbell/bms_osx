#!/usr/bin/env python3
"""Size-ratio stub check over tumatch.py --json output.

usage: stubs.py TUMATCH.json [--ratio R] [--min BYTES] [--objdir DIR] [--tu SUBSTR] [--pairs]

Retail rows of a TU (address order) are aligned with the TU object's functions (section, then
offset order) using the exact matches as anchors; misses between two anchors pair up by position,
and a name pairing from tumatch (status "diff") wins over position. Prints:
  small     pairs where ours is under R x retail's size (stubs, cut-down bodies)
  large     pairs where retail is under R x ours
  retail    retail misses of at least --min bytes left with no partner (unwritten code)
  ours      our non-exact functions of at least --min bytes left with no partner
"""
import argparse, difflib, json, os, re, subprocess, sys
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'client'))
from fnmatch_client import load_retail, obj_functions, retail_bytes  # noqa: E402
from objvt import vtables  # noqa: E402
from scanfn import RETAIL, feats  # noqa: E402

TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
OBJ = {200: 'hl2_clientmode', 302: 'hud_itempickup', 517: 'hud_chat'}
VT = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/client.json'


def demangle(ns):
    r = subprocess.run(['c++filt'], input='\n'.join(ns), capture_output=True, text=True)
    return r.stdout.split('\n')


def ordered(obj):
    with open(obj, 'rb') as f:
        idx = {s.name: i for i, s in enumerate(ELFFile(f).iter_sections())}
    fns = obj_functions(obj)
    return sorted(fns, key=lambda f: (f['section'] == '.text.startup', idx[f['section']], f['name']))


def client_name(n):
    """_ZN20CBlackMesaBaseWeapon... -> _ZN21C_BlackMesaBaseWeapon... (server labels on client code)."""
    m = re.match(r'(_ZN?K?)(\d+)C([A-Z]\w*)', n)
    if not m:
        return None
    ln = int(m.group(2))
    return m.group(1) + str(ln + 1) + 'C_' + n[len(m.group(1)) + len(m.group(2)) + 1:]


def retail_slots():
    """retail address -> [(class, table index, slot)] from the layouts lane's client vtables."""
    out = {}
    for cls, c in json.load(open(VT))['classes'].items():
        for ti, t in enumerate(c.get('tables', [])):
            for i, a in enumerate(t['addrs']):
                if a and a.startswith('0x'):
                    out.setdefault(int(a, 16), []).append((cls, ti, i))
    return out


def our_slot(vts, cls, ti, i):
    v = vts.get('_ZTV%d%s' % (len(cls), cls))
    if not v:
        return None
    starts = [k for k, s in enumerate(v) if s.startswith('_ZTI')]
    if ti >= len(starts):
        return None
    k = starts[ti] + 1 + i
    end = starts[ti + 1] - 1 if ti + 1 < len(starts) else len(v)
    return v[k] if k < end else None


def resolve(row, oname, vts, rslots):
    name = row['name']
    if name in oname:
        return oname[name]
    c = client_name(name) if name else None
    if c and c in oname:
        return oname[c]
    want = re.match(r'(\w+)::slot\d+$', name or '')
    for cls, ti, i in sorted(rslots.get(int(row['addr'], 16), []), key=lambda x: not (want and x[0] == want.group(1))):
        s = our_slot(vts, cls, ti, i)
        if s and s in oname:
            return oname[s]
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('json')
    ap.add_argument('--ratio', type=float, default=0.6)
    ap.add_argument('--min', type=int, default=32)
    ap.add_argument('--tu', default='')
    ap.add_argument('--pairs', action='store_true', help='print every pairing, not only the size outliers')
    ap.add_argument('--scan', action='store_true', help="scanfn.py's call/argument diff for every pairing")
    ap.add_argument('--objdir', default=os.path.join(TREE, 'game', 'client', 'obj_ccl'))
    a = ap.parse_args()
    out = []
    R = load_retail(RETAIL) if a.scan else None
    rslots = retail_slots()
    allvt = {}
    for fn in sorted(os.listdir(a.objdir)):
        if fn.endswith('.o'):
            for k, v in vtables(os.path.join(a.objdir, fn)).items():
                allvt.setdefault(k, v)
    for tu in json.load(open(a.json)):
        if a.tu not in tu['file']:
            continue
        obj = os.path.join(a.objdir, OBJ.get(tu['link'], os.path.basename(tu['file'])[:-4]) + '.o')
        if not os.path.exists(obj):
            out.append((tu['link'], 'noobj', '-', 0, 0, obj))
            continue
        ours = ordered(obj)
        oname = {f['name']: f for f in ours}
        rows = tu['rows']
        exact_names = {r['cls'] for r in rows if r['status'] == 'exact'}
        rk = [r['cls'] if r['status'] == 'exact' and r['cls'] in oname else '#r%d' % i for i, r in enumerate(rows)]
        ok = [f['name'] for f in ours]
        vts = dict(allvt, **vtables(obj))
        named = {}
        for r in rows:
            if r['status'] == 'exact':
                continue
            f = resolve(r, oname, vts, rslots)
            if f:
                named[r['addr']] = f
        used = {f['name'] for f in named.values()} | exact_names
        exact_sizes = {r['size'] for r in rows if r['status'] == 'exact'}
        used |= {f['name'] for f in ours if f['size'] in exact_sizes and f['name'] not in
                 {g['name'] for g in named.values()}}
        ours = [f for f in ours if f['section'] in ('.text', '.text.unlikely') or f['name'] in used]
        ok = [f['name'] for f in ours]
        pairs, lone_r, lone_o = [], [], []
        sm = difflib.SequenceMatcher(None, rk, ok, autojunk=False)
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == 'equal':
                continue
            gr = [r for r in rows[i1:i2] if r['status'] != 'exact' and r['addr'] not in named]
            go = [f for f in ours[j1:j2] if f['name'] not in used]
            for k in range(max(len(gr), len(go))):
                if k < len(gr) and k < len(go):
                    pairs.append((gr[k], go[k], 'pos'))
                elif k < len(gr):
                    lone_r.append(gr[k])
                else:
                    lone_o.append(go[k])
        pairs += [(r, named[r['addr']], '') for r in rows if r['addr'] in named]
        for r, f, how in pairs:
            if max(r['size'], f['size']) < a.min:
                continue
            if a.scan:
                fo, fr = feats(f['code']), feats(retail_bytes(R, int(r['addr'], 16), r['size']))
                d = ', '.join(f'{k} {fo[k]}/{fr[k]}' for k in sorted(set(fo) | set(fr)) if fo[k] != fr[k])
                if d:
                    out.append((tu['link'], 'scan' + how, r['addr'], f['size'], r['size'], f['name'] + ' = ' + d))
            elif a.pairs:
                out.append((tu['link'], 'pair' + how, r['addr'], f['size'], r['size'], f['name'] + ' = ' + (r['name'] or '?')))
            elif f['size'] < r['size'] * a.ratio:
                out.append((tu['link'], 'small' + how, r['addr'], f['size'], r['size'], f['name'] + ' = ' + (r['name'] or '?')))
            elif r['size'] < f['size'] * a.ratio:
                out.append((tu['link'], 'large' + how, r['addr'], f['size'], r['size'], f['name'] + ' = ' + (r['name'] or '?')))
        for r in lone_r:
            if r['size'] >= a.min:
                out.append((tu['link'], 'retail', r['addr'], 0, r['size'], r['name'] or '?'))
        for f in lone_o:
            if f['size'] >= a.min:
                out.append((tu['link'], 'ours', '-', f['size'], 0, f['name']))
    dm = demangle([o[5].replace(' = ', '\n') for o in out])
    k = 0
    for link, kind, addr, o, s, n in out:
        parts = n.count(' = ') + 1
        d = ' = '.join(dm[k:k + parts])
        k += parts
        print(f'{link:4} {kind:6} {addr:10} ours {o:6} retail {s:6}  {d[:150]}')


if __name__ == '__main__':
    main()
