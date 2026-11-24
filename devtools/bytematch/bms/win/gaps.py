#!/usr/bin/env python3
"""Show what a winmatch.py --json result leaves open on both sides.

usage: gaps.py RESULT.json [-n 40]

Ours: functions not found anywhere in retail, with the named partner's status.
Retail: the largest non-CRT retail functions nothing of ours matched, with their map name (if any)
and the closest of our unmatched functions by mnemonic similarity (a hint where the source differs).
"""
import argparse, difflib, json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import winmatch as W


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("result")
    ap.add_argument("-n", type=int, default=40)
    a = ap.parse_args()
    d = json.load(open(a.result))
    R = W.Retail(d["retail"], d["maps"], W.Namer())
    fs = d["functions"]
    miss = [f for f in fs if not f.get("found")]
    print("ours not found: %d functions, %d bytes" % (len(miss), sum(f["size"] for f in miss)))
    for f in sorted(miss, key=lambda f: -f["size"])[:a.n]:
        print("  %-10s %6d %6s %-22s %s" % (f["status"], f["size"], f.get("retail_size", ""), f["tu"][:22], f["name"][:100]))
    hit = set(f.get("retail") for f in fs if f["status"] in ("exact", "wrong_target")) | \
        set(f["found_at"] for f in fs if f.get("found_at"))
    un = sorted(((sz, va) for va, sz in R.all_starts.items() if va not in R.crt and sz and va not in hit), reverse=True)
    print("retail not covered: %d functions, %d bytes" % (len(un), sum(s for s, _ in un)))
    img = None
    if len(d["ours"]) == 1 and d["ours"][0].lower().endswith((".dll", ".exe")):
        img = W.Image(d["ours"][0])
    pool = [(f, W.mnemonics(img, f["va"], f["size"])) for f in miss if img is not None and f["size"] >= 16]
    for sz, va in un[:a.n]:
        name = sorted(n for n, _ in R.names.get(va, []))[:1]
        hint = ""
        if pool and sz >= 16:
            rm = W.mnemonics(R.img, va, sz)
            best = max(pool, key=lambda p: difflib.SequenceMatcher(None, p[1], rm, autojunk=False).quick_ratio())
            r = difflib.SequenceMatcher(None, best[1], rm, autojunk=False).ratio()
            if r >= 0.6:
                hint = "  ~%.2f %s" % (r, best[0]["name"][:60])
        print("  %6d %#x %s%s" % (sz, va, (name[0][:70] if name else "-"), hint))


if __name__ == "__main__":
    main()
