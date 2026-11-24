#!/usr/bin/env python3
"""Measure bms-win-r3 built Windows client.dll against retail 26713286 using .w2e maps.

Outputs JSONs to /Volumes/Expansion/mac-ports/blackmesa-work/windows/win3-out/measure/.
"""
import argparse, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
WIN2_DIR = os.path.abspath(os.path.join(HERE, "..", "win2"))
sys.path.insert(0, WIN_DIR)
sys.path.insert(0, WIN2_DIR)

os.environ["BMS_WINEPREFIX"] = os.environ.get(
    "BMS_WIN3_PREFIX",
    "/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-win3",
)

import measure2 as M2

DEFAULT_OUT = "/Volumes/Expansion/mac-ports/blackmesa-work/windows/win3-out/measure"


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("modules", nargs="*", default=["client_bms"])
    ap.add_argument("--out", default=DEFAULT_OUT)
    ap.add_argument("--tu", action="store_true")
    ap.add_argument("--labels", action="store_true")
    ap.add_argument("--compare", help="baseline JSON to diff against (checks lost_exact == 0)")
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
        print("| %s | %s | %d (%d B) | %d (%.2f%%) | %d | %d / %d (%.2f%%) | %d/%d (%.2f%%) |" % (
            mod_stem, tag, g("funcs"), g("bytes"), g("found"), pct(g("found_bytes"), g("bytes")),
            g("named"), g("exact"), g("strict"), pct(g("strict_bytes"), g("bytes")),
            g("retail_covered_funcs"), g("retail_own_funcs"), pct(g("retail_covered_bytes"), g("retail_own_bytes")),
        ), flush=True)
        if a.compare:
            base = json.load(open(a.compare))
            cur = json.load(open(os.path.join(a.out, mod_stem + ".json")))
            bmap = {f["name"]: f for f in base["functions"]}
            cmap = {f["name"]: f for f in cur["functions"]}
            gained_exact, lost_exact = [], []
            gained_found, lost_found = [], []
            for nm, cf in cmap.items():
                bf = bmap.get(nm)
                b_ex = bf and bf.get("status") == "exact"
                c_ex = cf.get("status") == "exact"
                b_fd = bf and bool(bf.get("found"))
                c_fd = bool(cf.get("found"))
                if c_ex and not b_ex:
                    gained_exact.append((cf["size"], nm))
                elif b_ex and not c_ex:
                    lost_exact.append((bf["size"], nm, cf.get("status")))
                if c_fd and not b_fd:
                    gained_found.append((cf["size"], nm))
                elif b_fd and not c_fd:
                    lost_found.append((bf["size"], nm))
            for nm, bf in bmap.items():
                if nm not in cmap:
                    if bf.get("status") == "exact":
                        lost_exact.append((bf["size"], nm, "MISSING"))
                    if bf.get("found"):
                        lost_found.append((bf["size"], nm))
            bs, cs = base["summary"], cur["summary"]
            print("\n=== DIFF vs %s ===" % a.compare)
            print("found_bytes : %+d B (%d -> %d, %.2f%% -> %.2f%%)" % (
                cs["found_bytes"] - bs["found_bytes"], bs["found_bytes"], cs["found_bytes"],
                pct(bs["found_bytes"], bs["bytes"]), pct(cs["found_bytes"], cs["bytes"])))
            print("strict_bytes: %+d B (%d -> %d, %.2f%% -> %.2f%%)" % (
                cs["strict_bytes"] - bs["strict_bytes"], bs["strict_bytes"], cs["strict_bytes"],
                pct(bs["strict_bytes"], bs["bytes"]), pct(cs["strict_bytes"], cs["bytes"])))
            print("gained_found: %d (+%d B), lost_found: %d (-%d B)" % (
                len(gained_found), sum(x[0] for x in gained_found),
                len(lost_found), sum(x[0] for x in lost_found)))
            print("gained_exact: %d (+%d B), lost_exact: %d (-%d B)" % (
                len(gained_exact), sum(x[0] for x in gained_exact),
                len(lost_exact), sum(x[0] for x in lost_exact)))
            if gained_found:
                print("  +FOUND:", [(sz, nm[:70]) for sz, nm in sorted(gained_found, reverse=True)[:25]])
            if lost_found:
                print("  -FOUND:", [(sz, nm[:70]) for sz, nm in sorted(lost_found, reverse=True)[:25]])
            if gained_exact:
                print("  +EXACT:", [(sz, nm[:70]) for sz, nm in sorted(gained_exact, reverse=True)[:25]])
            if lost_exact:
                print("  -EXACT:", [(sz, nm[:70], st) for sz, nm, st in sorted(lost_exact, reverse=True)[:25]])


if __name__ == "__main__":
    main()
