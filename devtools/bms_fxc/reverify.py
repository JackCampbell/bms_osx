#!/usr/bin/env python3
"""Re-run verify.py (every combo, at the level recorded, with the compiler recorded) for each shader in
recovered.tsv; exit 1 if any fails.

    reverify.py [REGEX] [--jobs N]
"""
import argparse
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
sys.path.insert(0, str(HERE))
import fxcclient
from verify import verify


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("match", nargs="?", default=".")
    parser.add_argument("--jobs", type=int, default=8)
    args = parser.parse_args()
    failed = []
    pools = {}
    try:
        for line in (HERE / "recovered.tsv").read_text().splitlines():
            if not line.strip() or line.startswith("#"):
                continue
            name, source, level, *rest = line.split("\t")
            if not re.search(args.match, name):
                continue
            d3dx = rest[0] if rest else "d3dx9_42"
            if d3dx not in pools:
                pools[d3dx] = fxcclient.Pool(args.jobs, d3dx)
            ok, report = verify(name, REPO / source, pools[d3dx], progress=False, equivalent=level == "equivalent")
            print("\n".join(report), flush=True)
            if not ok:
                failed.append(name)
    finally:
        for pool in pools.values():
            pool.close()
    print(f"{len(failed)} failed" + (": " + " ".join(failed) if failed else ""))
    return int(bool(failed))


if __name__ == "__main__":
    sys.exit(main())
