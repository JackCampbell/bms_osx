#!/usr/bin/env python3
"""Per-function comparison of winmatch JSONs: python3 compare_win.py OLD.json NEW.json [label].
Functions are paired by (tu, name, occurrence index). Prints summary deltas and lost/gained exact/found."""
import collections, json, re, sys
NORM = lambda n: re.sub(r"\?A0x[0-9a-f]{8}", "?A0xH", n)

def load(p):
    d = json.load(open(p))
    seen = collections.Counter()
    m = {}
    for f in d["functions"]:
        f["name"] = NORM(f["name"])
        k = (f.get("tu"), f["name"])
        seen[k] += 1
        m[(k, seen[k])] = f
    return d["summary"], m

def cmp(old, new, label=""):
    so, mo = load(old)
    sn, mn = load(new)
    ge, le, gf, lf, lost_names = [], [], [], [], []
    for k, f in mn.items():
        o = mo.get(k)
        ne = f.get("status") == "exact"
        oe = bool(o) and o.get("status") == "exact"
        nf = bool(f.get("found"))
        of = bool(o) and bool(o.get("found"))
        if ne and not oe: ge.append(f)
        if oe and not ne: le.append((o, f))
        if nf and not of: gf.append(f)
        if of and not nf: lf.append((o, f))
    new_exact_names = {f["name"] for f in mn.values() if f.get("status") == "exact"}
    new_found_names = {f["name"] for f in mn.values() if f.get("found")}
    moved = 0
    for k, o in mo.items():
        if k not in mn:
            # COMDAT/inline copy that moved to another TU: only lost if no exact/found copy of that name remains
            if o.get("status") == "exact":
                if o["name"] in new_exact_names: moved += 1
                else: le.append((o, None))
            if o.get("found") and o["name"] not in new_found_names: lf.append((o, None))
    pct = lambda a, b: 100.0 * a / max(1, b)
    for _s in (so, sn):
        for _k in ("exact","strict","strict_bytes","retail_covered_funcs","retail_own_funcs","retail_covered_bytes","retail_own_bytes","found","found_bytes"):
            _s.setdefault(_k, 0)
    out = []
    out.append("=== %s ===" % label)
    for tag, s in (("old", so), ("new", sn)):
        out.append("  %s: found %d/%d fns, %d/%d B (%.4f%%), exact %d strict %d (%d B strict, %.2f%% B), retail non-CRT %d/%d fns (%d/%d B = %.2f%%)" % (
            tag, s["found"], s["funcs"], s["found_bytes"], s["bytes"], pct(s["found_bytes"], s["bytes"]),
            s["exact"], s["strict"], s["strict_bytes"], pct(s["strict_bytes"], s["bytes"]),
            s["retail_covered_funcs"], s["retail_own_funcs"], s["retail_covered_bytes"], s["retail_own_bytes"],
            pct(s["retail_covered_bytes"], s["retail_own_bytes"])))
    if moved: out.append("  (%d exact COMDAT copies moved to another TU, counted as kept)" % moved)
    out.append("  delta: found %+d fns %+d B | exact +%d / -%d (%+d B) | found gained %d lost %d (%+d B)" % (
        sn["found"] - so["found"], sn["found_bytes"] - so["found_bytes"], len(ge), len(le),
        sum(f["size"] for f in ge) - sum(o["size"] for o, _ in le),
        len(gf), len(lf), sum(f["size"] for f in gf) - sum(o["size"] for o, _ in lf)))
    if le:
        items = sorted(((o["size"], o["name"], (f or {}).get("status", "MISSING"), o.get("tu")) for o, f in le), reverse=True)[:12]
        out.append("  LOST exact (top): " + "; ".join("%s %dB [%s %s]" % (n[:60], sz, st, tu) for sz, n, st, tu in items))
    if lf:
        items = sorted(((o["size"], o["name"], o.get("tu")) for o, f in lf), reverse=True)[:12]
        out.append("  LOST found (top): " + "; ".join("%s %dB [%s]" % (n[:60], sz, tu) for sz, n, tu in items))
    return "\n".join(out), len(le), len(lf), len(ge), len(gf)

if __name__ == "__main__":
    text, *_ = cmp(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else "")
    print(text)
