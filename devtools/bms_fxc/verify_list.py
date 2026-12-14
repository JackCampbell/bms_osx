#!/usr/bin/env python3
"""Fully verify every 'name<TAB>fxc' line of a list, appending JSON results.

    verify_list.py LIST.tsv OUT.jsonl [--jobs N]
"""
import argparse
import json
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import fxcclient
from survey import wait_for_idle_game
from verify import verify


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("list", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--jobs", type=int, default=8)
    args = parser.parse_args()
    done = set()
    if args.out.exists():
        done = {json.loads(l)["name"] for l in args.out.read_text().splitlines() if l.strip()}
    pool = fxcclient.Pool(args.jobs)
    try:
        with args.out.open("a") as out:
            for line in args.list.read_text().splitlines():
                name, fxc = line.split("\t")[:2]
                if name in done:
                    continue
                wait_for_idle_game()
                try:
                    ok, report = verify(name, fxc, pool, progress=False)
                except Exception as error:
                    ok, report = False, [f"error: {error}"]
                out.write(json.dumps(dict(name=name, fxc=fxc, ok=ok, report=report)) + "\n")
                out.flush()
                print(report[-1], flush=True)
    finally:
        pool.close()


if __name__ == "__main__":
    main()
