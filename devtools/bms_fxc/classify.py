#!/usr/bin/env python3
"""Summarise survey.py output into categories.

    classify.py SURVEY.jsonl [--candidates OUT.tsv]

a  a known tree's .fxc reproduces every sampled combo (candidate for a full match)
b  a Valve source of that name exists but does not reproduce retail (modified Valve shader)
   b-code: same combo layout, different bytecode; b-layout: the combo list itself changed
c  no source in any tree (Crowbar-original, or a Valve shader newer than the donor trees)
"""
import argparse
import collections
import json
import re
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import sources

VALVE_NAMED = re.compile(r"^(blurcombine|copyshader|debugshadowbuffer|depthcopy|fxaa|lightmapped_4wayblend|vertexcolor)_")


def classify(row):
    trees = row.get("trees", {})
    full = [t for t, e in trees.items() if e.get("layout") and e.get("sampled") and e.get("matched") == e.get("sampled")]
    if full:
        return "a", full[0]
    if trees:
        return ("b-code" if any(e.get("layout") for e in trees.values()) else "b-layout"), None
    return ("c-valve" if VALVE_NAMED.match(row["name"]) else "c-crowbar"), None


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("survey", type=Path)
    parser.add_argument("--candidates", type=Path, help="write 'name<TAB>fxc' for category a")
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args()
    rows = [json.loads(line) for line in args.survey.read_text().splitlines() if line.strip()]
    groups = collections.defaultdict(list)
    for row in rows:
        kind, tree = classify(row)
        groups[kind].append((row, tree))
    print(f"{len(rows)} shaders, {sum(r['combos'] for r in rows)} combos, {sum(r['programs'] for r in rows)} programs (distinct per shader)")
    for kind in sorted(groups):
        members = groups[kind]
        print(f"{kind:10} {len(members):4} shaders {sum(r['combos'] for r, _ in members):9} combos "
              f"{sum(r['programs'] for r, _ in members):8} programs")
        if args.list:
            print("    " + " ".join(sorted(r["name"] for r, _ in members)))
    if args.candidates:
        with args.candidates.open("w") as out:
            for row, tree in groups["a"]:
                root, fxc = sources.find(tree, row["name"])
                out.write(f"{row['name']}\t{root / fxc}\n")


if __name__ == "__main__":
    main()
