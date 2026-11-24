#!/usr/bin/env python3
"""Measure bms-win-r5 built Windows modules against retail 26713286 using .w2e maps.

Outputs JSONs to /Volumes/Expansion/mac-ports/blackmesa-work/windows/win5-out/measure/.
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
WIN2_DIR = os.path.abspath(os.path.join(HERE, "..", "win2"))
sys.path.insert(0, WIN_DIR)
sys.path.insert(0, WIN2_DIR)

os.environ["BMS_WINEPREFIX"] = "/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-win5"

import measure2 as M2

DEFAULT_OUT = "/Volumes/Expansion/mac-ports/blackmesa-work/windows/win5-out/measure"


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("modules", nargs="+")
    ap.add_argument("--out", default=DEFAULT_OUT)
    ap.add_argument("--tu", action="store_true")
    ap.add_argument("--labels", action="store_true")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    pct = lambda x, y: 100.0 * x / max(1, y)
    print("| module | map | our fns (B) | found (% B) | named | exact / strict (% B) | retail non-CRT covered (% B) |")
    print("|---|---|---|---|---|---|---|")
    for n in a.modules:
        mod_stem, s, tag = M2.measure_one(n, a.out, tu=a.tu, labels=a.labels)
        if s is None:
            print("| %s | - | %s | | | | |" % (mod_stem, tag))
            continue
        g = lambda k: s.get(k, 0)
        print("| %s | %s | %d (%d B) | %d (%.1f%%) | %d | %d / %d (%.1f%%) | %d/%d (%.1f%%) |" % (
            mod_stem, tag, g("funcs"), g("bytes"), g("found"), pct(g("found_bytes"), g("bytes")),
            g("named"), g("exact"), g("strict"), pct(g("strict_bytes"), g("bytes")),
            g("retail_covered_funcs"), g("retail_own_funcs"), pct(g("retail_covered_bytes"), g("retail_own_bytes")),
        ), flush=True)


if __name__ == "__main__":
    main()
