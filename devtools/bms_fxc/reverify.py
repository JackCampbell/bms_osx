#!/usr/bin/env python3
"""Re-run verify.py (every combo) for each shader in recovered.tsv; exit 1 if any fails.

    reverify.py [REGEX] [--jobs N]
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("match", nargs="?", default=".")
    parser.add_argument("--jobs", default="8")
    args = parser.parse_args()
    failed = []
    for line in (HERE / "recovered.tsv").read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        name, source = line.split("\t")[:2]
        if not re.search(args.match, name):
            continue
        result = subprocess.run([sys.executable, str(HERE / "verify.py"), name, str(REPO / source), "--jobs", args.jobs])
        if result.returncode:
            failed.append(name)
    print(f"{len(failed)} failed" + (": " + " ".join(failed) if failed else ""))
    return int(bool(failed))


if __name__ == "__main__":
    sys.exit(main())
