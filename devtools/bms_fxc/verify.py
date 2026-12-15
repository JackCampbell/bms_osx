#!/usr/bin/env python3
"""Check that an .fxc reproduces a retail Black Mesa shader byte for byte, or with --equiv equivalently.

    verify.py VCS_NAME FXC [--equiv] [--sample N] [--jobs N]

Without --sample every combo is checked: the combo layout and the skip expression must give exactly
retail's set of combos, and every combo must compile to retail's bytecode. Combos whose preprocessed
source is identical are compiled once. With --sample N only N static combos are compiled.
With --equiv a combo also passes when its program is equivalent to retail's (see equiv.py): the same
instructions once uniforms are named through the CTAB and literal constants are resolved to values.
With --d3dx d3dx9_31 the source is compiled with that older D3DX instead of retail's.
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
import equiv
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


def verify(name, fxc, pool, sample=0, show=3, progress=True, equivalent=False):
    """(ok, report lines)."""
    started = time.time()
    fxc = Path(fxc)
    cfg = combos.Config(fxc, name)
    data, dynamic_count, keys, where = retail(name)
    problems = check_layout(cfg, data, dynamic_count, keys, where) if not sample else []
    if problems and problems[0].startswith("layout"):
        return False, problems
    if sample:
        step = max(1, len(keys) // sample)
        keys = keys[::step][:sample]
    root, source = fxc.resolve().parent, fxc.name
    checked = compiled = exact = 0
    bad = []
    for first in range(0, len(keys), 64):
        work = []
        for key, target in keys[first:first + 64]:
            block = vcs.static_combo(data, target, *where[target], dynamic_count)
            work += [(key * dynamic_count + d, code) for d, code in sorted(block.items())]
        if sample:
            groups = {i: [item] for i, item in enumerate(work)}
        else:
            def digest(server, item):
                hr, text, errors = server.preprocess(root, source, cfg.profile, cfg.macros(item[0]))
                return hashlib.blake2b(text, digest_size=16).digest() if hr == 0 else ("error", item[0])
            groups = {}
            for item, key in zip(work, pool.map(digest, work)):
                groups.setdefault(key, []).append(item)

        def build(server, members):
            hr, out, errors = server.compile(root, source, cfg.profile, cfg.macros(members[0][0]))
            results = []
            for combo, code in members:
                if out == code:
                    results.append((combo, "exact", ""))
                elif out and equivalent:
                    same, reason = equiv.compare(server.disassemble(code), server.disassemble(out))
                    results.append((combo, "equivalent" if same else None, "" if same else reason))
                else:
                    results.append((combo, None, "" if out else errors))
            return results

        for results in pool.map(build, list(groups.values())):
            compiled += 1
            for combo, level, errors in results:
                checked += 1
                exact += level == "exact"
                if not level:
                    bad.append((combo, errors))
        if progress:
            print(f"\r{checked} combos, {compiled} compiles, {len(bad)} mismatched", end="", file=sys.stderr, flush=True)
    if progress:
        print(file=sys.stderr)
    report = []
    for combo, errors in bad[:show]:
        report.append(f"mismatch: combo {combo} {cfg.values(combo)}" + (f"\n{errors.strip()[-600:]}" if errors.strip() else ""))
    report += problems
    kind = f"sample of {len(keys)} static combos" if sample else "all combos"
    level = f", {exact} byte-identical" if equivalent else ""
    report.append(f"{name}: {checked - len(bad)}/{checked} combos match ({kind}{level}, {compiled} compiles, "
                  f"{time.time() - started:.0f}s)")
    return not (bad or problems), report


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name")
    parser.add_argument("fxc", type=Path)
    parser.add_argument("--equiv", action="store_true", help="accept equivalent programs, not only identical ones")
    parser.add_argument("--sample", type=int, default=0)
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--show", type=int, default=3, help="mismatching combos to list")
    parser.add_argument("--d3dx", choices=sorted(fxcclient.D3DX), default="d3dx9_42")
    args = parser.parse_args()
    pool = fxcclient.Pool(args.jobs, args.d3dx)
    try:
        ok, report = verify(args.name, args.fxc, pool, args.sample, args.show, equivalent=args.equiv)
    finally:
        pool.close()
    print("\n".join(report))
    return int(not ok)


if __name__ == "__main__":
    sys.exit(main())
