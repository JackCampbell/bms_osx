#!/usr/bin/env python3
"""Hold-out check of the position-based placement.

For each module, hide a random share of the functions that the full run anchored by symbol, re-run
the assignment and count how often the hidden functions land in the same file:
  unnamed   the function loses its name (as in a stripped binary: engine.so's unnamed regions)
  unknown   the name stays but the leak no longer defines it (as for a Crowbar-added function)

usage: validate.py [--share 0.15] [--seed 1] [module ...]
"""
import argparse, collections, json, os, random, sys
import cfg, elfmod, leakdb
from assign import RF, assign


def run(mod, share, seed, mode):
    db = leakdb.DB(mod, 'srv')
    srv = elfmod.Module(cfg.srv_path(mod))
    refs = srv.string_refs(srv.source_strings())

    def fresh():
        return [RF(a, srv.funcs[a].size, srv.funcs[a].name, srv.funcs[a].dem) for a in srv.starts]
    base = fresh()
    tus = assign(base, db, refs)
    truth = {f.addr: tus[f.tu].path for f in base if f.ev == 'symbol' and f.tu is not None and f.block == 'main'}
    rnd = random.Random(seed)
    hide = set(rnd.sample(sorted(truth), int(len(truth) * share)))
    funcs = fresh()
    saved = {}
    if mode == 'unnamed':
        for f in funcs:
            if f.addr in hide:
                f.name = f.dem = f.q = f.c = None
    else:
        for f in funcs:
            if f.addr in hide:
                b = f.base
                saved[b] = db.mg_tu.pop(b, None)
                db.q_tu.pop(f.q, None)
    tus2 = assign(funcs, db, refs)
    res = collections.Counter()
    byev = collections.defaultdict(collections.Counter)
    for f in funcs:
        if f.addr not in hide:
            continue
        got = tus2[f.tu].path if f.tu is not None else None
        ok = 'right' if got == truth[f.addr] else ('unplaced' if got is None else 'wrong')
        res[ok] += 1
        byev[f.ev or 'none'][ok] += 1
    return dict(hidden=len(hide), **res, by_evidence={k: dict(v) for k, v in byev.items()})


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--share', type=float, default=0.15)
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('mods', nargs='*')
    a = ap.parse_args()
    out = {}
    for mod in a.mods or cfg.ORDER:
        out[mod] = {m: run(mod, a.share, a.seed, m) for m in ('unnamed', 'unknown')}
        for m, r in out[mod].items():
            n = r['hidden']
            print(f'{mod:20s} {m:8s} hidden {n:5d} right {100 * r.get("right", 0) / max(n, 1):5.1f}% '
                  f'wrong {100 * r.get("wrong", 0) / max(n, 1):5.1f}% unplaced {100 * r.get("unplaced", 0) / max(n, 1):5.1f}%',
                  flush=True)
    json.dump(out, open(os.path.join(cfg.OUT, 'validation.json'), 'w'), indent=1)


if __name__ == '__main__':
    sys.exit(main())
