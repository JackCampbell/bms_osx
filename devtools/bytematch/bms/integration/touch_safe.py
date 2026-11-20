#!/usr/bin/env python3
"""Mark objects current when the only dependencies newer than them are declaration-only header edits.

usage: touch_safe.py [-n] [--pch] --safe HDR [--safe HDR ...] OBJDIR ...
  HDR: tree-relative path (public/view_shared.h) or an object-dir-relative file (cbase.h.gch).
Each <obj>.o whose .P lists only safe files (or none) among the dependencies newer than the .o
gets its mtime set to now; every other object is left for make. Run it only on object dirs whose
makefile hasn't changed and after rebuilding any PCH that includes a safe header. Only for edits that cannot change the
code of a TU that compiled without them (new non-virtual declarations, unused inline functions).
"""
import argparse
import os
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../../.."))


def deps(pfile):
    text = open(pfile).read().replace("\\\n", " ")
    first = text.split("\n\n")[0]
    return first.split(":", 1)[1].split() if ":" in first else []


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-n", action="store_true")
    ap.add_argument("--pch", action="store_true", help="the object dir's PCH was rebuilt")
    ap.add_argument("--safe", action="append", default=[])
    ap.add_argument("objdirs", nargs="+")
    a = ap.parse_args()
    now = time.time()
    for od in a.objdirs:
        safe = {os.path.join(ROOT, s) for s in a.safe} | {os.path.abspath(os.path.join(od, s)) for s in a.safe}
        touched = left = 0
        for name in sorted(os.listdir(od)):
            if not name.endswith(".o"):
                continue
            obj = os.path.join(od, name)
            pf = obj[:-2] + ".P"
            if not os.path.exists(pf):
                left += 1
                continue
            mt = os.path.getmtime(obj)
            newer = []
            for d in deps(pf):
                p = d.replace("/workspace/src", ROOT) if d.startswith("/workspace/src") else os.path.join(os.path.dirname(od), d)
                p = os.path.abspath(p)
                if os.path.exists(p) and os.path.getmtime(p) > mt:
                    newer.append(p)
            # --pch: no newer .P dependency counts as safe too, because the rebuilt .gch is a
            # makefile-only prerequisite that the .P files don't list.
            if (newer or a.pch) and all(p in safe for p in newer):
                touched += 1
                if not a.n:
                    os.utime(obj, (now, now))
            elif newer:
                left += 1
                print(f"rebuild {obj}: {', '.join(os.path.relpath(p, ROOT) for p in newer if p not in safe)}")
        print(f"# {od}: touched {touched}, left for make {left}")


if __name__ == "__main__":
    main()
