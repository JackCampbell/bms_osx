#!/usr/bin/env python3
"""Same-name code comparison: retail server_srv.so vs the scout g++-4.8 reference objects.

For every retail function whose (clone-stripped, ctor/dtor-normalized) name is defined in a reference
object, the best level over all copies:
  exact  same size, bytes equal outside relocated fields and outgoing branch operands
  canon  same normalized instruction stream (nops dropped, internal branches as indices, values of
         relocated instructions wildcarded)
  shape  same mnemonic/operand-shape sequence; immediates and displacements may differ
         (typically struct offsets or constants changed by Crowbar headers)
  differ none of the above (size ratio recorded)
Output: scratch/compare_srv.json {addr: [level, best ref object, ref size, retail size]}"""
import json, pickle, re, sys
import cfg

sys.path.insert(0, cfg.SYMBOLS)
from gccanchor import canon  # noqa: E402

CLONE = re.compile(r'(\.(part|isra|constprop|cold|lto_priv)\.\d+)+$')


def norm(n):
    n = CLONE.sub('', n)
    return re.sub(r'([CD])[0-3](E|I)', r'\1x\2', n)


def main(argv):
    out = argv[0] if argv else cfg.scratch('compare_srv.json')
    R = json.load(open(cfg.scratch('retail_srv.json')))
    objs = pickle.load(open(f'{cfg.WORK}/refobjs.pkl', 'rb'))
    by = {}
    for ok, o in objs.items():
        for f in o['funcs']:
            by.setdefault(norm(f['name']), []).append((ok, f))
    data = open(cfg.SRV, 'rb').read()   # .text file offset == vaddr in this image
    res = {}
    lv = {'exact': 0, 'canon': 0, 'shape': 0, 'differ': 0}
    for f in R['funcs']:
        if not f['names']:
            continue
        cands = []
        seen = set()
        for n in f['names']:
            for c in by.get(norm(n), ()):
                if id(c[1]) not in seen:
                    seen.add(id(c[1]))
                    cands.append(c)
        if not cands:
            continue
        a, sz = f['a'], f['size']
        rc = data[a:a + sz]
        best = None
        rcan = None
        for ok, rf in cands:
            code, mask = rf['code'], rf['mask']
            level = 'differ'
            if len(code) == sz and all(m == 0 or x == y for x, y, m in zip(code, rc, mask)):
                level = 'exact'
            else:
                if rcan is None:
                    rcan = canon(rc) or []
                oc = canon(code, mask) or []
                if oc and len(oc) == len(rcan):
                    if all(x[0] == y[0] and (x[1] is None or x[1] == y[1]) for x, y in zip(oc, rcan)):
                        level = 'canon'
                    elif all(x[0] == y[0] for x, y in zip(oc, rcan)):
                        level = 'shape'
            rank = ('exact', 'canon', 'shape', 'differ').index(level)
            cand = (rank, abs(len(code) - sz), ok, len(code), level)
            if best is None or cand < best:
                best = cand
            if rank == 0:
                break
        res[a] = [best[4], best[2], best[3], sz]
        lv[best[4]] += 1
    json.dump(res, open(out, 'w'))
    print(f'{len(res)} retail functions with a same-name reference function: {lv} -> {out}')


if __name__ == '__main__':
    main(sys.argv[1:])
