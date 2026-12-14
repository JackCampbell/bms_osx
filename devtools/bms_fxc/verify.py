#!/usr/bin/env python3
"""Check that an .fxc reproduces a retail Black Mesa shader byte for byte.

    verify.py VCS_NAME FXC [--sample N] [--jobs N]

Without --sample every combo is checked: the combo layout and the skip expression must give exactly
retail's set of combos, and every combo must compile to retail's bytecode. Combos whose preprocessed
source is identical are compiled once. With --sample N only N static combos are compiled.
Exit status 0 means a full match.
"""
import argparse
import hashlib
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import combos
import fxcclient
import vcs

CACHE = fxcclient.WORK / "vcs"


def retail(name):
    data = vcs.load(name, cache=CACHE)
    dynamic_count, _, spans, aliases = vcs.layout(data)
    where = {key: (start, end) for key, start, end in spans}
    keys = sorted([(key, key) for key, _, _ in spans] + list(aliases))
    return data, dynamic_count, keys, where


def check_layout(cfg, data, dynamic_count, keys, where):
    import numpy as np
    total = vcs.header(data)[1]
    problems = []
    if (cfg.total, cfg.num_dynamic) != (total, dynamic_count):
        return [f"layout: source has {cfg.total} combos / {cfg.num_dynamic} dynamic, retail {total} / {dynamic_count}"]
    present = []
    for key, target in keys:
        block = vcs.static_combo(data, target, *where[target], dynamic_count)
        present.append(np.array(sorted(block), dtype=np.int64) + key * dynamic_count)
    present = np.concatenate(present)
    kept = np.concatenate(list(cfg.kept()))
    if not np.array_equal(present, kept):
        extra = np.setdiff1d(kept, present)
        missing = np.setdiff1d(present, kept)
        problems.append(f"skips: source keeps {len(kept)} combos, retail has {len(present)}; "
                        f"{len(extra)} extra (first {extra[:5].tolist()}), {len(missing)} missing (first {missing[:5].tolist()})")
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name")
    parser.add_argument("fxc", type=Path)
    parser.add_argument("--sample", type=int, default=0)
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--show", type=int, default=3, help="mismatching combos to list")
    args = parser.parse_args()
    started = time.time()
    cfg = combos.Config(args.fxc, args.name)
    data, dynamic_count, keys, where = retail(args.name)
    problems = check_layout(cfg, data, dynamic_count, keys, where) if not args.sample else []
    if problems and problems[0].startswith("layout"):
        print("\n".join(problems))
        return 1
    if args.sample:
        step = max(1, len(keys) // args.sample)
        keys = keys[::step][:args.sample]
    root, fxc = args.fxc.resolve().parent, args.fxc.name
    pool = fxcclient.Pool(args.jobs)
    checked = compiled = 0
    bad = []
    try:
        for first in range(0, len(keys), 64):
            work = []
            for key, target in keys[first:first + 64]:
                block = vcs.static_combo(data, target, *where[target], dynamic_count)
                work += [(key * dynamic_count + d, code) for d, code in sorted(block.items())]
            if args.sample:
                groups = {i: [item] for i, item in enumerate(work)}
            else:
                def digest(server, item):
                    hr, text, errors = server.preprocess(root, fxc, cfg.profile, cfg.macros(item[0]))
                    return hashlib.blake2b(text, digest_size=16).digest() if hr == 0 else ("error", item[0])
                groups = {}
                for item, key in zip(work, pool.map(digest, work)):
                    groups.setdefault(key, []).append(item)

            def build(server, members):
                hr, out, errors = server.compile(root, fxc, cfg.profile, cfg.macros(members[0][0]))
                return [(combo, out == code, errors) for combo, code in members]

            for results in pool.map(build, list(groups.values())):
                compiled += 1
                for combo, ok, errors in results:
                    checked += 1
                    if not ok:
                        bad.append((combo, errors))
            print(f"\r{checked} combos, {compiled} compiles, {len(bad)} mismatched", end="", file=sys.stderr, flush=True)
    finally:
        pool.close()
        print(file=sys.stderr)
    for combo, errors in bad[:args.show]:
        print(f"mismatch: combo {combo} {cfg.values(combo)}" + (f"\n{errors.strip()[-600:]}" if errors.strip() else ""))
    print("\n".join(problems))
    kind = f"sample of {len(keys)} static combos" if args.sample else "all combos"
    print(f"{args.name}: {checked - len(bad)}/{checked} combos match ({kind}, {compiled} compiles, "
          f"{time.time() - started:.0f}s)")
    return int(bool(bad or problems))


if __name__ == "__main__":
    sys.exit(main())
