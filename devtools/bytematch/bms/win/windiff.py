#!/usr/bin/env python3
"""Side-by-side disassembly of one function, ours vs retail, from a winmatch.py --json result.

usage: windiff.py RESULT.json NAME-SUBSTRING [--retail 0xADDR]

Lines whose normalised bytes differ are marked '*'; relocated fields are shown as their target
(our symbol / retail map name or import) so wrong targets stand out.
"""
import argparse, difflib, json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import winmatch as W


def lines(img, va, size, names):
    norm, fields = W.pe_fields(img, va, size)
    fmap = dict((o, t) for o, n, k, t in fields)
    out = []
    for i in W._cs.disasm(img.read(va, size), va):
        off = i.address - va
        txt = "%s %s" % (i.mnemonic, i.op_str)
        for o in range(off, off + i.size):
            if o in fmap:
                t = fmap[o]
                nm = names(t)
                if nm:
                    txt += "   ; -> %s" % nm[:70]
        key = norm[off:off + i.size].hex() + i.mnemonic
        out.append((key, "%5x  %s" % (off, txt)))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("result")
    ap.add_argument("name")
    ap.add_argument("--retail", help="retail address to compare against instead of the named partner")
    a = ap.parse_args()
    d = json.load(open(a.result))
    f = next((f for f in d["functions"] if a.name in f["name"]), None)
    if not f:
        sys.exit("no function matching %s" % a.name)
    namer = W.Namer()
    R = W.Retail(d["retail"], d["maps"], namer)
    img, funcs, tnames = W.pdb_functions(d["ours"][0], namer)
    rva = int(a.retail, 16) if a.retail else f.get("retail") or f.get("found_at")
    if not rva:
        sys.exit("%s has no retail partner; pass --retail" % f["name"])
    rsz = R.all_starts.get(rva) or f["size"]
    ours = lines(img, f["va"], f["size"], lambda t: sorted(tnames.get(t, []))[:1] and sorted(tnames[t])[0])
    theirs = lines(R.img, rva, rsz, lambda t: sorted(R.target_names(t) or [])[:1] and sorted(R.target_names(t))[0])
    print("ours   %s %d B @%#x\nretail %#x %d B %s" % (f["name"], f["size"], f["va"], rva, rsz,
                                                    sorted(n for n, _ in R.names.get(rva, []))[:1]))
    sm = difflib.SequenceMatcher(None, [k for k, _ in ours], [k for k, _ in theirs], autojunk=False)
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        n = max(i2 - i1, j2 - j1)
        for k in range(n):
            l = ours[i1 + k][1] if i1 + k < i2 else ""
            r = theirs[j1 + k][1] if j1 + k < j2 else ""
            print("%s %-62s | %s" % (" " if op == "equal" else "*", l[:62], r[:80]))


if __name__ == "__main__":
    main()
