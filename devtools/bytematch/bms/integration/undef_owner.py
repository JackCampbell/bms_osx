#!/usr/bin/env python3
"""Attribute a module's undefined link symbols: where retail defines them and who references them.

usage: undef_owner.py --objdir DIR --undef FILE (--retail-so SO | --retail-map MAP)
                      [--manifest server.manifest.json] [--tsv OUT]

FILE: link-log symbol list ("COUNT NAME" or "NAME", demangled). For each symbol prints whether
retail defines it (exported/local symbol table of a _srv module, or a round-3 name map for a
stripped one), the retail TU holding that address (manifest), and our source files referencing it
with their owning lanes (owner.py).
"""
import argparse
import bisect
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from owner import owner  # noqa: E402

NM = "/opt/homebrew/opt/llvm/bin/llvm-nm"
CXXFILT = "/opt/homebrew/opt/llvm/bin/llvm-cxxfilt"


def retail_from_so(path):
    out = subprocess.run([NM, "-C", "--defined-only", path], capture_output=True, text=True).stdout
    names = {}
    for line in out.splitlines():
        parts = line.split(" ", 2)
        if len(parts) == 3:
            names.setdefault(parts[2], int(parts[0], 16))
    return names


def retail_from_map(path):
    rows = [line.split() for line in open(path) if line[:2] == "0x"]
    mangled = [r[1] for r in rows]
    dem = subprocess.run([CXXFILT], input="\n".join(mangled), capture_output=True,
                         text=True).stdout.splitlines()
    names = {}
    for r, d in zip(rows, dem):
        names.setdefault(re.sub(r"\.(part|isra|constprop)\.\d+$", "", d), int(r[0], 16))
    return names


def manifest_index(path):
    m = json.load(open(path))
    spans = []
    funcs = {}
    for t in m["tus"]:
        for f in t["functions"]:
            funcs[f[0]] = t["file"]
        for key in ("srv_range", "data_bss"):
            r = t.get(key)
            if r:
                spans.append((r[0], r[1], t["file"]))
    spans.sort()
    return spans, funcs


def retail_tu(index, addr):
    spans, funcs = index
    if addr in funcs:
        return funcs[addr]
    starts = [s[0] for s in spans]
    i = bisect.bisect_right(starts, addr) - 1
    if i >= 0 and spans[i][0] <= addr <= spans[i][1]:
        return spans[i][2]
    before = spans[i][2] if i >= 0 else "?"
    after = spans[i + 1][2] if i + 1 < len(spans) else "?"
    return f"between {before} and {after}"


def references(objdir):
    refs = {}
    for name in sorted(os.listdir(objdir)):
        if not name.endswith(".o"):
            continue
        obj = os.path.join(objdir, name)
        src = name[:-2] + ".cpp"
        dep = obj[:-2] + ".P"
        if os.path.exists(dep):
            m = re.search(r"(\S+\.(?:cpp|cc|c))\b", open(dep).read(4096))
            if m:
                src = os.path.normpath(m.group(1).replace("/workspace/src/", ""))
        out = subprocess.run([NM, "-C", "-u", obj], capture_output=True, text=True).stdout
        for line in out.splitlines():
            sym = line.strip()
            if sym.startswith("U "):
                sym = sym[2:]
            refs.setdefault(sym, set()).add(src)
    return refs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--objdir", required=True)
    ap.add_argument("--undef", required=True)
    ap.add_argument("--retail-so")
    ap.add_argument("--retail-map")
    ap.add_argument("--manifest")
    ap.add_argument("--tsv")
    a = ap.parse_args()
    retail = retail_from_so(a.retail_so) if a.retail_so else retail_from_map(a.retail_map)
    spans = manifest_index(a.manifest) if a.manifest else None
    refs = references(a.objdir)
    rows = []
    for line in open(a.undef):
        sym = re.sub(r"^\s*\d+\s+", "", line.rstrip("\n")).strip()
        if not sym:
            continue
        addr = retail.get(sym)
        where = "-"
        if addr is not None and spans:
            where = retail_tu(spans, addr)
        users = sorted(refs.get(sym, ()))
        owners = sorted({owner(u).split(" (")[0] for u in users})
        definer = owner(where).split(" (")[0] if "/" in where and not where.startswith("between") else "-"
        rows.append((sym, "yes" if addr is not None else "no", where, definer, ",".join(owners),
                     " ".join(users[:4]) + (f" +{len(users) - 4}" if len(users) > 4 else "")))
    out = open(a.tsv, "w") if a.tsv else sys.stdout
    out.write("symbol\tin_retail\tretail_tu\tdefining_owner\treferencing_owners\treferenced_from\n")
    for r in rows:
        out.write("\t".join(r) + "\n")


if __name__ == "__main__":
    main()
