#!/usr/bin/env python3
"""Merge winmatch.py --json results of one static library against several retail modules.

usage: libunion.py [--tu] RESULT.json...

/OPT:REF keeps a different subset of a static library in each retail module, so a library function
counts as located when any module names it or contains its bytes, and as exact/found when any
module has it exact/found. Percentages are over located functions (what Black Mesa links at all)
and over every function the library defines.
"""
import argparse, collections, json

RANK = {"exact": 5, "wrong_target": 4, "same_ops": 3, "near": 2, "different": 1, "size": 1, "unnamed": 0}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("results", nargs="+")
    ap.add_argument("--tu", action="store_true")
    ap.add_argument("--list-misses", action="store_true")
    a = ap.parse_args()
    best = {}
    for p in a.results:
        for r in json.load(open(p))["functions"]:
            k = (r["tu"], r["name"])
            b = best.setdefault(k, dict(r, found=False, where=[]))
            if RANK[r["status"]] > RANK[b["status"]]:
                b.update(status=r["status"], retail=r.get("retail"))
            if r.get("found"):
                b["found"] = True
                b["where"].append(p)
    tot = collections.Counter()
    by = collections.defaultdict(collections.Counter)
    for (tu, _), r in best.items():
        loc = r["status"] != "unnamed" or r["found"]
        for c in (tot, by[tu]):
            c["funcs"] += 1
            c["bytes"] += r["size"]
            if loc:
                c["loc"] += 1
                c["loc_bytes"] += r["size"]
            if r["status"] == "exact":
                c["exact"] += 1
                c["exact_bytes"] += r["size"]
            if r["found"]:
                c["found"] += 1
                c["found_bytes"] += r["size"]
    p = lambda x, y: 100.0 * x / max(1, y)
    print("%d results: %d functions (%d B); located %d (%d B)" % (len(a.results), tot["funcs"], tot["bytes"], tot["loc"], tot["loc_bytes"]))
    print("  found %d = %.1f%% of located bytes (%.1f%% of all); named exact %d = %.1f%% of located bytes" % (
        tot["found"], p(tot["found_bytes"], tot["loc_bytes"]), p(tot["found_bytes"], tot["bytes"]),
        tot["exact"], p(tot["exact_bytes"], tot["loc_bytes"])))
    if a.tu:
        for tu in sorted(by):
            c = by[tu]
            print("  %-30s %4d fns, located %4d, found %4d (%5.1f%% of located B)" % (
                tu[:30], c["funcs"], c["loc"], c["found"], p(c["found_bytes"], c["loc_bytes"])))
    if a.list_misses:
        for (tu, n), r in sorted(best.items()):
            if (r["status"] != "unnamed" or r["found"]) and not r["found"]:
                print("  MISS %-10s %6d %-24s %s" % (r["status"], r["size"], tu[:24], n[:110]))


if __name__ == "__main__":
    main()
