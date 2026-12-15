#!/usr/bin/env python3
"""Check an .fxc against a retail Black Mesa shader on a covering set of combos.

    cover.py VCS_NAME FXC [--jobs N] [--strength T] [--seed S] [--list] [--d3dx d3dx9_31]

The covering set is a small subset of retail's combos in which every combination of values of any
T combo defines (default 3) that occurs in retail occurs at least once. Each combo in it is checked
like verify.py --equiv. The source's combo layout and skips must give exactly retail's set of combos.

Everything slow goes through one cache (cache.sqlite under the work directory): preprocessed-source
digests, compiled bytecode keyed by preprocessed source, disassembly, equivalence results and
retail's combo list. Combos whose preprocessed source is identical compile once, across runs and
across shaders, so a rerun after an edit only compiles the combos the edit changed. --d3dx compiles with
another D3DX (see fxcclient.D3DX); its builds are cached apart from retail's compiler.
"""
import argparse
import hashlib
import itertools
import re
import sqlite3
import sys
import time
from pathlib import Path

import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import combos
import equiv
import fxcclient
import vcs
from verify import retail

CACHE = fxcclient.WORK / "cache.sqlite"
CRASHED = "fxcserver crashed"
EQUIV_VERSION = hashlib.blake2b(Path(equiv.__file__).read_bytes(), digest_size=8).digest()


def h(*parts):
    d = hashlib.blake2b(digest_size=16)
    for p in parts:
        d.update(p if isinstance(p, bytes) else str(p).encode("latin-1"))
        d.update(b"\0")
    return d.digest()


class Cache:
    def __init__(self, path=CACHE):
        self.db = sqlite3.connect(str(path))
        self.db.executescript("""
            create table if not exists pp (key blob primary key, digest blob);
            create table if not exists obj (digest blob primary key, code blob, err text);
            create table if not exists dis (key blob primary key, text text);
            create table if not exists eq (key blob primary key, ok int, reason text);
            create table if not exists present (key blob primary key, combos blob);
        """)

    def get(self, table, columns, keys):
        """{key: value} for the keys present; value is a tuple when several columns are asked for."""
        out = {}
        keys = list(keys)
        key = "digest" if table == "obj" else "key"
        width = len(columns.split(","))
        for first in range(0, len(keys), 500):
            chunk = keys[first:first + 500]
            for row in self.db.execute(f"select {key}, {columns} from {table} where {key} in ({','.join('?' * len(chunk))})", chunk):
                out[row[0]] = row[1:] if width > 1 else row[1]
        return out

    def put(self, table, rows):
        if rows:
            width = len(rows[0])
            self.db.executemany(f"insert or replace into {table} values ({','.join('?' * width)})", rows)
            self.db.commit()


def include_closure(fxc):
    """Digest of the .fxc and every file it can #include (all branches, so it is conservative)."""
    seen, order, todo = set(), [], [fxc.resolve()]
    while todo:
        path = todo.pop()
        if path in seen or not path.exists():
            continue
        seen.add(path)
        text = path.read_bytes()
        order.append((path.name, text))
        for name in re.findall(rb'^\s*#\s*include\s*["<]([^">]+)[">]', text, re.M):
            name = name.decode("latin-1")
            for base in (path.parent, fxc.resolve().parent):
                if (base / name).exists():
                    todo.append((base / name).resolve())
                    break
    return h(*(p for item in sorted(order) for p in item))


def retail_present(cache, name, data, dynamic_count, keys, where):
    key = h("present", data)
    got = cache.get("present", "combos", [key])
    if key in got:
        return np.frombuffer(got[key], dtype=np.int64)
    parts = []
    for skey, target in keys:
        block = vcs.static_combo(data, target, *where[target], dynamic_count)
        parts.append(np.array(sorted(block), dtype=np.int64) + skey * dynamic_count)
    present = np.sort(np.concatenate(parts))
    cache.put("present", [(key, present.tobytes())])
    return present


def covering_set(cfg, present, strength, seed):
    """Indices into `present` forming a strength-way covering set."""
    names, spans, columns = [], [], []
    rest = present.copy()
    for name, lo, hi in cfg.defines:
        span = hi - lo + 1
        if span > 1:
            names.append(name)
            spans.append(span)
            columns.append((rest % span).astype(np.int8))
        rest //= span
    if not names:
        return np.arange(min(1, len(present)))
    V = np.stack(columns, axis=1)
    t = min(strength, len(names))
    groups = list(itertools.combinations(range(len(names)), t))
    mult = np.array([[int(np.prod([spans[c] for c in g[k + 1:]])) for k in range(t)] for g in groups], dtype=np.int64)
    sizes = np.array([int(np.prod([spans[c] for c in g])) for g in groups], dtype=np.int64)
    offset = np.concatenate([[0], np.cumsum(sizes)[:-1]])
    cols = np.array(groups, dtype=np.int64)

    def codes(rows):
        return (rows[:, cols] * mult).sum(axis=2) + offset

    feasible = np.zeros(int(sizes.sum()), dtype=bool)
    for g, (group, m, off) in enumerate(zip(groups, mult, offset)):
        code = np.zeros(len(V), dtype=np.int64)
        for c, k in zip(group, m):
            code += V[:, c].astype(np.int64) * k
        feasible[off + np.flatnonzero(np.bincount(code, minlength=sizes[g]))] = True
    uncovered = feasible.copy()
    rng = np.random.default_rng(seed)
    chosen = []
    while True:
        open_codes = np.flatnonzero(uncovered)
        if not len(open_codes):
            break
        target = open_codes[rng.integers(len(open_codes))]
        g = int(np.searchsorted(offset, target, side="right") - 1)
        local = target - offset[g]
        mask = np.ones(len(V), dtype=bool)
        for c, k in zip(groups[g], mult[g]):
            mask &= V[:, c] == local // k
            local %= k
        candidates = np.flatnonzero(mask)
        if len(candidates) > 64:
            candidates = rng.choice(candidates, 64, replace=False)
        cand_codes = codes(V[candidates].astype(np.int64))
        best = int(np.argmax(uncovered[cand_codes].sum(axis=1)))
        chosen.append(candidates[best])
        uncovered[cand_codes[best]] = False
    return np.array(sorted(set(chosen)), dtype=np.int64)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("name")
    ap.add_argument("fxc")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--strength", type=int, default=3)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--list", action="store_true", help="print the covering set and exit")
    ap.add_argument("--d3dx", choices=sorted(fxcclient.D3DX), default="d3dx9_42")
    args = ap.parse_args()
    t0 = time.time()
    fxc = Path(args.fxc)
    cfg = combos.Config(fxc, args.name)
    data, dynamic_count, keys, where = retail(args.name)
    cache = Cache()
    present = retail_present(cache, args.name, data, dynamic_count, keys, where)
    problems = []
    if (cfg.total, cfg.num_dynamic) != (vcs.header(data)[1], dynamic_count):
        problems.append(f"layout: source has {cfg.total} combos / {cfg.num_dynamic} dynamic, "
                        f"retail {vcs.header(data)[1]} / {dynamic_count}")
    else:
        kept = np.concatenate(list(cfg.kept()))
        if not np.array_equal(kept, present):
            problems.append(f"skips: source keeps {len(kept)} combos, retail has {len(present)}")
    for p in problems:
        print("BAD " + p, flush=True)
    picked = present[covering_set(cfg, present, args.strength, args.seed)]
    print(f"# {len(picked)} combos cover {len(present)} at strength {args.strength} ({time.time() - t0:.0f}s)", flush=True)
    if args.list:
        for c in picked:
            print(c)
        return 0

    target = dict(keys)
    code = {}
    for skey in sorted(set((picked // dynamic_count).tolist())):
        block = vcs.static_combo(data, target[skey], *where[target[skey]], dynamic_count)
        for c in picked[picked // dynamic_count == skey]:
            code[int(c)] = block[int(c) % dynamic_count]

    root, source = fxc.resolve().parent, fxc.name
    closure = include_closure(fxc)
    compiler = () if args.d3dx == "d3dx9_42" else (args.d3dx,)
    ppkey = {int(c): h("pp", closure, source, cfg.profile, cfg.macros(int(c)), *compiler) for c in picked}
    digest = cache.get("pp", "digest", ppkey.values())
    missing = [c for c in ppkey if ppkey[c] not in digest]
    pool = fxcclient.Pool(args.jobs, args.d3dx)
    try:
        def preprocess(server, c):
            for _ in range(3):
                hr, text, errors = server.preprocess(root, source, cfg.profile, cfg.macros(c))
                if errors != CRASHED:
                    break
            # A combo that fails to preprocess compiles on its own, keyed by this exact source and combo.
            return c, hr, h("obj", cfg.profile, text, *compiler) if hr == 0 else h("pp-failed", ppkey[c])
        rows = [(ppkey[c], d, hr) for c, hr, d in pool.map(preprocess, missing)]
        cache.put("pp", [(k, d) for k, d, hr in rows if hr == 0])
        digest.update({k: d for k, d, hr in rows})
        groups = {}
        for c in ppkey:
            groups.setdefault(digest[ppkey[c]], []).append(c)
        built = cache.get("obj", "code, err", groups)
        todo = [(d, members[0]) for d, members in groups.items() if d not in built]

        def build(server, item):
            d, c = item
            for _ in range(3):
                hr, out, errors = server.compile(root, source, cfg.profile, cfg.macros(c))
                if errors != CRASHED:
                    break
            return d, out, errors.strip()
        rows = list(pool.map(build, todo))
        cache.put("obj", [row for row in rows if row[2] != CRASHED])
        built.update({d: (out, err) for d, out, err in rows})
        compiles = len(rows)

        mine = {c: built[digest[ppkey[c]]] for c in ppkey}
        results = {}
        need = {}
        for c, (out, err) in mine.items():
            if not out:
                results[c] = (False, "ERR " + (err.splitlines()[-1] if err else ""))
            elif out == code[c]:
                results[c] = (True, "exact")
            else:
                need[c] = h("eq", EQUIV_VERSION, code[c], out)
        known = cache.get("eq", "ok, reason", need.values())
        disneed = {}
        for c, k in need.items():
            if k in known:
                ok, reason = known[k]
                results[c] = (bool(ok), reason or "equivalent")
            else:
                for blob in (code[c], mine[c][0]):
                    disneed[h("dis", blob)] = blob
        texts = cache.get("dis", "text", disneed)
        rows = list(pool.map(lambda server, item: (item[0], server.disassemble(item[1])),
                             [(k, b) for k, b in disneed.items() if k not in texts]))
        cache.put("dis", rows)
        texts.update(dict(rows))
    finally:
        pool.close()
    rows = []
    for c, k in need.items():
        if c in results:
            continue
        ok, reason = equiv.compare(texts[h("dis", code[c])], texts[h("dis", mine[c][0])])
        results[c] = (ok, reason or "equivalent")
        rows.append((k, int(ok), reason))
    cache.put("eq", rows)

    bad = sorted(c for c, (ok, _) in results.items() if not ok)
    for c in bad:
        values = cfg.values(c)
        print(f"BAD {c} {results[c][1]} :: " + " ".join(f"{k}={v}" for k, v in values.items() if v), flush=True)
    exact = sum(1 for ok, reason in results.values() if reason == "exact")
    status = "PASS" if not bad and not problems else "FAIL"
    print(f"{status} {args.name}: {len(results) - len(bad)}/{len(results)} ok, {exact} byte-identical, "
          f"{compiles} compiles, {time.time() - t0:.0f}s", flush=True)
    return 0 if status == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
