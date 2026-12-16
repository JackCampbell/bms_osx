#!/usr/bin/env python3
"""Classify every retail shader: does a known stdshaders tree's .fxc reproduce it?

    survey.py OUT.jsonl [--samples N] [--jobs N] [--match REGEX]

For each retail VCS (streamed from the game VPKs) it records the combo layout, the number of combos
and distinct programs, and for every tree in sources.TREES that has a matching .fxc, how many sampled
combos compile byte-identical with the retail compiler.
"""
import argparse
import hashlib
import json
import re
import subprocess
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import combos
import fxcclient
import sources
import vcs


def wait_for_idle_game():
    while (subprocess.run(["pgrep", "-x", "bms_osx"], capture_output=True).returncode == 0
           or subprocess.run(["pgrep", "-f", "[m]ac-game"], capture_output=True).returncode == 0):
        time.sleep(60)


def pick(spans, count):
    if len(spans) <= count:
        return list(range(len(spans)))
    return sorted({round(i * (len(spans) - 1) / (count - 1)) for i in range(count)})


def survey_one(pool, name, data, samples):
    version, total, dynamic_count, flags, centroid, records, crc = vcs.header(data)
    _, _, spans, aliases = vcs.layout(data)
    chosen = set(pick(spans, samples))
    sample = []
    present = 0
    distinct = set()
    for i, (key, start, end) in enumerate(spans):
        block = vcs.static_combo(data, key, start, end, dynamic_count)
        present += len(block)
        distinct.update(hashlib.blake2b(code, digest_size=16).digest() for code in block.values())
        if i in chosen and block:
            keys = sorted(block)
            for d in {keys[0], keys[-1]}:
                sample.append((key * dynamic_count + d, block[d]))
    where = {key: (start, end) for key, start, end in spans}
    for key, target in aliases:
        present += len(vcs.static_combo(data, target, *where[target], dynamic_count))
    row = dict(name=name, total=total, dynamic=dynamic_count, centroid=centroid, flags=flags,
               statics=len(spans), aliases=len(aliases), combos=present, programs=len(distinct), trees={})
    for tree in sources.TREES:
        found = sources.find(tree, name)
        if not found:
            continue
        root, fxc = found
        entry = dict(fxc=fxc)
        row["trees"][tree] = entry
        try:
            cfg = combos.Config(root / fxc, name)
        except Exception as error:
            entry["error"] = f"config: {error}"
            continue
        entry.update(total=cfg.total, dynamic=cfg.num_dynamic, centroid=cfg.centroid)
        if (cfg.total, cfg.num_dynamic) != (total, dynamic_count):
            entry["layout"] = False
            continue
        entry["layout"] = True
        entry["skipped_present"] = sum(cfg.skipped(c) for c, _ in sample)

        def check(server, item):
            combo, code = item
            hr, out, errors = server.compile(root, fxc, cfg.profile, cfg.macros(combo))
            return out == code, hr, errors if out != code and not out else ""

        results = list(pool.map(check, sample))
        entry["sampled"] = len(results)
        entry["matched"] = sum(ok for ok, _, _ in results)
        failures = [e for ok, hr, e in results if not ok and e]
        if failures:
            entry["compile_error"] = failures[0][-400:]
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("out", type=Path)
    parser.add_argument("--samples", type=int, default=8, help="static combos sampled per shader")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--match", default=".")
    args = parser.parse_args()
    done = set()
    if args.out.exists():
        done = {json.loads(line)["name"] for line in args.out.read_text().splitlines() if line.strip()}
    pool = fxcclient.Pool(args.jobs)
    try:
        with args.out.open("a") as out:
            for name, _, data in vcs.read_shader_archives(vcs.GAME):
                if name in done or not re.search(args.match, name):
                    continue
                wait_for_idle_game()
                started = time.time()
                try:
                    row = survey_one(pool, name, data, args.samples)
                except Exception as error:
                    row = dict(name=name, error=str(error))
                row["seconds"] = round(time.time() - started, 1)
                done.add(name)
                out.write(json.dumps(row) + "\n")
                out.flush()
                print(name, row.get("seconds"), flush=True)
    finally:
        pool.close()


if __name__ == "__main__":
    main()
