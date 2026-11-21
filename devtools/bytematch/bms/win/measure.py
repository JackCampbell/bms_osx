#!/usr/bin/env python3
"""Measure built Windows modules against retail 26713286 and print a markdown table.

usage: measure.py [--out DIR] [MODULE...]     (default: tier0 vstdlib shaderapidx9 + libs tier1 mathlib)

DLL modules: winmatch.py on <project>/Release/<name>.dll (+ PDB) vs the retail DLL. Static libraries:
winmatch.py on <project>/Release/<name>.lib vs each retail module in LIB_HOSTS, merged by
libunion.py logic (located = named or found in any module). JSON per run goes to --out.
"""
import argparse, collections, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import manifest as M

DEPOT = "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286"
RETAIL = {"tier0": "bin/tier0.dll", "vstdlib": "bin/vstdlib.dll", "shaderapidx9": "bin/shaderapidx9.dll",
          "materialsystem": "bin/materialsystem.dll", "studiorender": "bin/studiorender.dll",
          "datacache": "bin/datacache.dll", "vphysics": "bin/vphysics.dll", "engine": "bin/engine.dll",
          "filesystem_stdio": "bin/filesystem_stdio.dll", "inputsystem": "bin/inputsystem.dll",
          "stdshader_dx9": "bin/stdshader_dx9.dll", "launcher": "bin/launcher.dll",
          "vrad_dll": "bin/vrad_dll.dll", "vvis_dll": "bin/vvis_dll.dll", "bsppack": "bin/bsppack.dll",
          "vtex_dll": "bin/vtex_dll.dll", "mdllib": "bin/mdllib.dll", "vpk": "bin/vpk.exe",
          "bspzip": "bin/bspzip.exe", "captioncompiler": "bin/captioncompiler.exe", "unicode": "bin/unicode.dll",
          "vbsp": "bin/vbsp.exe", "studiomdl": "bin/studiomdl.exe", "vbspinfo": "bin/vbspinfo.exe",
          "vtf2tga": "bin/vtf2tga.exe", "height2normal": "bin/height2normal.exe",
          "height2ssbump": "bin/height2ssbump.exe", "normal2ssbump": "bin/normal2ssbump.exe",
          "mksheet": "bin/mksheet.exe", "splitskybox": "bin/splitskybox.exe",
          "motionmapper": "bin/motionmapper.exe", "vrad_launcher": "bin/vrad.exe",
          "vvis_launcher": "bin/vvis.exe", "vtex_launcher": "bin/vtex.exe",
          "pfm2tgas": "bin/pfm2tgas.exe", "dmxconvert": "bin/dmxconvert.exe",
          "dmxedit": "bin/dmxedit.exe", "glview": "bin/glview.exe",
          "soundsystem": "bin/soundsystem.dll", "vaudio_speex": "bin/vaudio_speex.dll",
          "shadercompile_dll": "bin/shadercompile_dll.dll", "texturecompile_dll": "bin/texturecompile_dll.dll",
          "shadercompile_launcher": "bin/shadercompile.exe", "video_services": "bin/video_services.dll",
          "AdminServer": "bin/AdminServer.dll", "sourcevr": "bin/sourcevr.dll",
          "elementviewer": "bin/elementviewer.exe", "hlmv": "bin/hlmv.exe",
          "filesystemopendialog": "bin/FileSystemOpenDialog.dll", "qc_eyes": "bin/QC_Eyes.exe",
          "hlfaceposer": "bin/hlfaceposer.exe", "mysql_wrapper": "bin/mysql_wrapper.dll",
          "hammer_dll": "bin/hammer_dll.dll"}
# Retail coverage starts at the first object built from this tree (prebuilt code is linked first).
RETAIL_FROM = {"shaderapidx9": "0x10031400"}
LIBS = {"tier1", "mathlib", "tier2", "bitmap", "interfaces"}
LIB_HOSTS = ["bin/engine", "bms/bin/client", "bms/bin/server", "bin/materialsystem", "bin/studiorender",
             "bin/vphysics", "bin/shaderapidx9", "bin/datacache", "bin/vstdlib", "bin/filesystem_stdio", "bin/GameUI"]


def wm(retail, ours, out, extra=()):
    subprocess.run([sys.executable, os.path.join(HERE, "winmatch.py"), retail, ours, "--json", out] + list(extra),
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    return json.load(open(out))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("modules", nargs="*", default=[
        "tier0", "vstdlib", "shaderapidx9", "materialsystem", "studiorender",
        "datacache", "vphysics", "inputsystem", "filesystem_stdio", "stdshader_dx9",
        "tier1", "mathlib"])
    ap.add_argument("--out", default="/Volumes/Storage/sco/bms-survey/win-r1-scratch/measure")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    p = lambda x, y: 100.0 * x / max(1, y)
    print("| module | our functions | found (bytes) | named | named exact (strict) | retail non-CRT covered |")
    print("|---|---|---|---|---|---|")
    for name in a.modules:
        m = M.module(name)
        rel = os.path.join(M.REPO, m["project_dir"], "Release")
        if name in LIBS:
            best = {}
            for h in LIB_HOSTS:
                r = os.path.join(DEPOT, h + ".dll")
                if not os.path.exists(r):
                    continue
                d = wm(r, os.path.join(rel, m["output"] + ".lib"), os.path.join(a.out, "%s_%s.json" % (name, os.path.basename(h))))
                for f in d["functions"]:
                    b = best.setdefault((f["tu"], f["name"]), dict(size=f["size"], loc=False, found=False, exact=False))
                    b["loc"] |= f["status"] != "unnamed" or bool(f.get("found"))
                    b["found"] |= bool(f.get("found"))
                    b["exact"] |= f["status"] == "exact"
            c = collections.Counter()
            for b in best.values():
                if b["loc"]:
                    c["n"] += 1
                    c["b"] += b["size"]
                    for k in ("found", "exact"):
                        if b[k]:
                            c[k] += 1
                            c[k + "b"] += b["size"]
            print("| %s (lib, %d retail modules) | %d located of %d | %d (%.1f%%) | | %d (%.1f%%) | |" % (
                name, len(LIB_HOSTS), c["n"], len(best), c["found"], p(c["foundb"], c["b"]), c["exact"], p(c["exactb"], c["b"])))
            continue
        ext = ".exe" if m["type"] == "exe" else ".dll"
        dll = os.path.join(rel, m["output"] + ext)
        if not os.path.exists(dll) or name not in RETAIL:
            print("| %s | not built | | | | |" % name)
            continue
        extra = ["--retail-from", RETAIL_FROM[name]] if name in RETAIL_FROM else []
        s = wm(os.path.join(DEPOT, RETAIL[name]), dll, os.path.join(a.out, name + ".json"), extra)["summary"]
        print("| %s | %d (%d B) | %d (%.1f%%) | %d | %d / %d (%.1f%%) | %d/%d (%.1f%%) |" % (
            name, s["funcs"], s["bytes"], s["found"], p(s["found_bytes"], s["bytes"]), s.get("named", 0), s.get("exact", 0), s.get("strict", 0),
            p(s.get("strict_bytes", 0), s["bytes"]), s["retail_covered_funcs"], s["retail_own_funcs"],
            p(s["retail_covered_bytes"], s["retail_own_bytes"])))


if __name__ == "__main__":
    main()
