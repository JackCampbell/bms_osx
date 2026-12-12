#!/usr/bin/env python3
"""bms-int-9 Windows measurement: win2/measure2.py's measure_one (`.w2e` maps) for every module, JSON per module.

usage: measure9.py [--r1] [--out DIR] [--tu] MODULE...
       measure9.py --game-only --out DIR
  default  win-r2/r3/r5 modules (win2 RETAIL table: Core-16, tools): <project>/Release/<output>.{dll,exe}
  --r1     win-r1/r4 modules measured exactly like win/measure.py (retail table + RETAIL_FROM; static libs too)
Output dir: $BMS_INT9_OUT/measure (default windows/int9-out/measure).
"""
import argparse, os, subprocess, sys, json

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
WIN2_DIR = os.path.abspath(os.path.join(HERE, "..", "win2"))
sys.path.insert(0, WIN_DIR)
sys.path.insert(0, WIN2_DIR)
os.environ.setdefault("BMS_WINEPREFIX", os.environ.get("BMS_INT9_PREFIX", "/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-int9"))
OUT = os.environ.get("BMS_INT9_OUT", "/Volumes/Expansion/mac-ports/blackmesa-work/windows/int9-out")

import measure2 as M2
import measure as M1
import manifest as M

pct = lambda x, y: 100.0 * x / max(1, y)


def row(mod_stem, s, tag):
    g = lambda k: s.get(k, 0)
    return "| %s | %s | %d (%d B) | %d (%.4f%%) | %d | %d / %d (%.4f%%) | %d/%d (%.2f%%) |" % (
        mod_stem, tag, g("funcs"), g("bytes"), g("found"), pct(g("found_bytes"), g("bytes")),
        g("named"), g("exact"), g("strict"), pct(g("strict_bytes"), g("bytes")),
        g("retail_covered_funcs"), g("retail_own_funcs"), pct(g("retail_covered_bytes"), g("retail_own_bytes")))


def measure_r1(name, out):
    """win/measure.py's DLL/EXE path for NAME, with the .w2e map winmatch finds (winmatch picks its default map)."""
    m = M.module(name)
    rel = os.path.join(M.REPO, m["project_dir"], "Release")
    ext = ".exe" if m["type"] == "exe" else ".dll"
    dll = os.path.join(rel, m["output"] + ext)
    if not os.path.exists(dll) or name not in M1.RETAIL:
        return name, None, "not built"
    extra = ["--retail-from", M1.RETAIL_FROM[name]] if name in M1.RETAIL_FROM else []
    map_stem = os.path.splitext(os.path.basename(M1.RETAIL[name]))[0]
    mp, tag = M2.find_map(map_stem)
    if mp:
        extra += ["--map", mp]
    out_json = os.path.join(out, name + ".json")
    subprocess.run([sys.executable, os.path.join(WIN_DIR, "winmatch.py"), os.path.join(M1.DEPOT, M1.RETAIL[name]), dll,
                    "--json", out_json] + extra, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    return name, json.load(open(out_json))["summary"], tag


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("modules", nargs="*")
    ap.add_argument("--game-only", action="store_true", help="use the playable Win32 build plan")
    ap.add_argument("--r1", action="store_true")
    ap.add_argument("--out", default=os.path.join(OUT, "measure"))
    ap.add_argument("--tu", action="store_true")
    a = ap.parse_args()
    if a.game_only:
        if a.modules or a.r1:
            ap.error("--game-only selects the projects and builders automatically")
        sys.path.insert(0, os.path.dirname(HERE))
        from game_functions import windows_projects
        a.modules = windows_projects()
    elif not a.modules:
        ap.error("supply module names or --game-only")
    os.makedirs(a.out, exist_ok=True)
    print("| module | map | our fns (B) | found (% B) | named | exact / strict (% B) | retail non-CRT covered (% B) |")
    print("|---|---|---|---|---|---|---|")
    for n in a.modules:
        r1 = a.r1 or (a.game_only and n in M1.RETAIL and n not in M2.RETAIL)
        stem, s, tag = measure_r1(n, a.out) if r1 else M2.measure_one(n, a.out, tu=a.tu)
        print(row(stem, s, tag) if s else "| %s | - | %s | | | | |" % (stem, tag), flush=True)


if __name__ == "__main__":
    main()
