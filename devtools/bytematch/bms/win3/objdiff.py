#!/usr/bin/env python3
"""Fast COFF .obj vs retail client.dll function matcher & side-by-side diff for bms-win-r3.

usage:
  objdiff.py OBJ_PATH --list
  objdiff.py OBJ_PATH NAME_SUBSTRING [--retail 0xADDR] [--context 4] [--all]
"""
import argparse, difflib, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
sys.path.insert(0, WIN_DIR)
import winmatch as W

RETAIL = "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286/bms/bin/client.dll"
MAP = "/Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.win.map.w2e"


def coff_lines(f):
    norm, fields = f["norm"]
    fmap = dict((o, t) for o, n, k, t in fields)
    out = []
    for i in W._cs.disasm(f["raw"], 0):
        off = i.address
        txt = "%s %s" % (i.mnemonic, i.op_str)
        for o in range(off, off + i.size):
            if o in fmap:
                txt += "   ; -> %s" % fmap[o][:70]
        key = norm[off:off + i.size].hex() + i.mnemonic
        out.append((key, "%5x  %s" % (off, txt)))
    return out


def retail_lines(R, rva, rsz):
    norm, fields = W.pe_fields(R.img, rva, rsz)
    fmap = dict((o, t) for o, n, k, t in fields)
    out = []
    for i in W._cs.disasm(R.img.read(rva, rsz), rva):
        off = i.address - rva
        txt = "%s %s" % (i.mnemonic, i.op_str)
        for o in range(off, off + i.size):
            if o in fmap:
                t = fmap[o]
                nms = sorted(R.target_names(t) or [])
                if nms:
                    txt += "   ; -> %s" % nms[0][:70]
                else:
                    # Try reading float/double/string at rdata if applicable
                    txt += "   ; -> 0x%x" % t
        key = norm[off:off + i.size].hex() + i.mnemonic
        out.append((key, "%5x  %s" % (off, txt)))
    return out


def lookup_retail(R, keys):
    for k in keys:
        if k in R.by_key:
            return sorted(R.by_key[k])[0]
    for k in keys:
        b = W.bare(k)
        if b in R.by_bare and len(R.by_bare[b]) == 1:
            return next(iter(R.by_bare[b]))
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("obj")
    ap.add_argument("name", nargs="?")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--retail", help="explicit retail VA (hex)")
    ap.add_argument("--context", type=int, default=4)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--binary", default=RETAIL)
    ap.add_argument("--map", default=MAP)
    a = ap.parse_args()

    namer = W.Namer()
    R = W.Retail(a.binary, [a.map], namer)
    funcs = W.coff_functions(a.obj, namer)

    if a.list or not a.name:
        rtext = R.img.text
        for f in sorted(funcs, key=lambda x: -x["size"]):
            if f["size"] < 20:
                continue
            rva = lookup_retail(R, f["keys"])
            fd = bool(W.found(f["norm"], R, rtext, limit=1))
            if fd:
                st = "EXACT" if rva and W.compare(f["norm"], W.pe_fields(R.img, rva, R.size.get(rva, f["size"]))) else "FOUND"
            elif rva:
                rsz = R.size.get(rva, f["size"])
                st = W.classify(f["raw"], f, R.img, rva, rsz)
            else:
                st = "unnamed"
            if not fd or a.all:
                print("%5d B | %-10s | %s | %s" % (
                    f["size"], st, ("0x%08x" % rva) if rva else "          ", f["name"][:95]))
        return

    f = next((x for x in funcs if x["name"] == a.name), None) or next((x for x in funcs if a.name in x["name"]), None)
    if not f:
        sys.exit("no function matching %s in %s" % (a.name, a.obj))
    rva = int(a.retail, 16) if a.retail else lookup_retail(R, f["keys"])
    if not rva:
        sys.exit("%s has no retail map partner; pass --retail" % f["name"])
    rsz = R.size.get(rva) or R.all_starts.get(rva) or f["size"]
    ours = coff_lines(f)
    theirs = retail_lines(R, rva, rsz)
    print("ours   %s %d B\nretail %#x %d B %s" % (
        f["name"], f["size"], rva, rsz, sorted(n for n, _ in R.names.get(rva, []))[:1]))
    sm = difflib.SequenceMatcher(None, [k for k, _ in ours], [k for k, _ in theirs], autojunk=False)
    opcodes = sm.get_opcodes()
    if a.all:
        for op, i1, i2, j1, j2 in opcodes:
            n = max(i2 - i1, j2 - j1)
            for k in range(n):
                l = ours[i1 + k][1] if i1 + k < i2 else ""
                r = theirs[j1 + k][1] if j1 + k < j2 else ""
                print("%s %-62s | %s" % (" " if op == "equal" else "*", l[:62], r[:80]))
    else:
        diffs = 0
        for grp in sm.get_grouped_opcodes(a.context):
            print("--- hunk ---")
            for op, i1, i2, j1, j2 in grp:
                if op != "equal":
                    diffs += max(i2 - i1, j2 - j1)
                n = max(i2 - i1, j2 - j1)
                for k in range(n):
                    l = ours[i1 + k][1] if i1 + k < i2 else ""
                    r = theirs[j1 + k][1] if j1 + k < j2 else ""
                    print("%s %-62s | %s" % (" " if op == "equal" else "*", l[:62], r[:80]))
        print("=== total differing lines: %d (ratio=%.4f) ===" % (diffs, sm.ratio()))


if __name__ == "__main__":
    main()
