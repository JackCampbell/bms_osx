#!/usr/bin/env python3
"""Measure bms-win-r2 built Windows modules against retail 26713286 using .w2 maps.

Outputs JSONs to /Volumes/Expansion/mac-ports/blackmesa-work/windows/win2-out/measure/ (off Storage).
"""
import argparse, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
sys.path.insert(0, WIN_DIR)
sys.path.insert(0, HERE)

import manifest as M
import build2 as B2

DEPOT = "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286"
MAPS = "/Volumes/Storage/sco/bms-survey/symbols/out/26713286"
DEFAULT_OUT = "/Volumes/Expansion/mac-ports/blackmesa-work/windows/win2-out/measure"

RETAIL = {
    "unitlib": ("bin/unitlib.dll", "unitlib"),
    "shaderapiempty": ("bin/shaderapiempty.dll", "shaderapiempty"),
    "launcher_main": ("bms.exe", "bms"),
    "launcher": ("bin/launcher.dll", "launcher"),
    "vgui2": ("bin/vgui2.dll", "vgui2"),
    "vguimatsurface": ("bin/vguimatsurface.dll", "vguimatsurface"),
    "blackmesaui": ("bin/BlackMesaUI.dll", "BlackMesaUI"),
    "GameUI2": ("bin/GameUI2.dll", "GameUI2"),
    "vaudio_vorbis": ("bin/vaudio_vorbis.dll", "vaudio_vorbis"),
    "gameui": ("bin/GameUI.dll", "GameUI"),
    "serverbrowser": ("bin/ServerBrowser.dll", "ServerBrowser"),
    "engine": ("bin/engine.dll", "engine"),
    "server_bms": ("bms/bin/server.dll", "server"),
    "client_bms": ("bms/bin/client.dll", "client"),
    "tier0": ("bin/tier0.dll", "tier0"),
    "vstdlib": ("bin/vstdlib.dll", "vstdlib"),
    "dedicated": ("bin/dedicated.dll", "dedicated"),
    "replay": ("bin/replay.dll", "replay"),
    "soundemittersystem": ("bin/soundemittersystem.dll", "soundemittersystem"),
    "scenefilecache": ("bin/scenefilecache.dll", "scenefilecache"),
    "bsppack": ("bin/bsppack.dll", "bsppack"),
    "stdshader_dbg": ("bin/stdshader_dbg.dll", "stdshader_dbg"),
    "mdllib": ("bin/mdllib.dll", "mdllib"),
    "unicode": ("bin/unicode.dll", "unicode"),
    "video_services": ("bin/video_services.dll", "video_services"),
    "vpk": ("bin/vpk.exe", "vpk"),
    "bspzip": ("bin/bspzip.exe", "bspzip"),
    "captioncompiler": ("bin/captioncompiler.exe", "captioncompiler"),
    "vvis_dll": ("bin/vvis_dll.dll", "vvis_dll"),
    "vvis_launcher": ("bin/vvis.exe", "vvis"),
    "vrad_dll": ("bin/vrad_dll.dll", "vrad_dll"),
    "vrad_launcher": ("bin/vrad.exe", "vrad"),
    "vbsp": ("bin/vbsp.exe", "vbsp"),
    "vbspinfo": ("bin/vbspinfo.exe", "vbspinfo"),
    "vtex_dll": ("bin/vtex_dll.dll", "vtex_dll"),
    "vtex_launcher": ("bin/vtex.exe", "vtex"),
    "vtf2tga": ("bin/vtf2tga.exe", "vtf2tga"),
    "splitskybox": ("bin/splitskybox.exe", "splitskybox"),
    "height2normal": ("bin/height2normal.exe", "height2normal"),
    "height2ssbump": ("bin/height2ssbump.exe", "height2ssbump"),
    "normal2ssbump": ("bin/normal2ssbump.exe", "normal2ssbump"),
    "mksheet": ("bin/mksheet.exe", "mksheet"),
    "pfm2tgas": ("bin/pfm2tgas.exe", "pfm2tgas"),
    "glview": ("bin/glview.exe", "glview"),
    "shadercompile_launcher": ("bin/shadercompile.exe", "shadercompile"),
    "dmxconvert": ("bin/dmxconvert.exe", "dmxconvert"),
    "motionmapper": ("bin/motionmapper.exe", "motionmapper"),
    "studiomdl": ("bin/studiomdl.exe", "studiomdl"),
}


def find_map(map_stem):
    if map_stem == "vaudio_vorbis":
        return os.path.join(M.REPO, "vaudio_vorbis", "retail.win.map"), "local"
    for ext, tag in ((".win.map.w2e", ".w2e"), (".win.map.w2d", ".w2d"), (".win.map.w2c", ".w2c"), (".win.map.w2b", ".w2b"), (".win.map.w2", ".w2"), (".win.map", ".win")):
        p = os.path.join(MAPS, map_stem + ext)
        if os.path.exists(p):
            return p, tag
    return None, "none"


def measure_one(name, out_dir, tu=False, labels=False):
    key = B2.resolve_module_name(name)
    mod_stem = os.path.splitext(os.path.basename(key))[0] if key.endswith(".vpc") else key
    if key.lower() == "blackmesaui":
        mod_stem = "blackmesaui"
        m = dict(output="BlackMesaUI", project_dir=mod_stem, type="dll")
    else:
        m = M.module(key)
    outname = B2.OUTPUT_OVERRIDE.get(mod_stem, m["output"])
    ext = ".exe" if m["type"] == "exe" else ".dll"
    ours = os.path.join(M.REPO, m["project_dir"], "Release", outname + ext)
    if not os.path.exists(ours) or mod_stem not in RETAIL:
        return mod_stem, None, "not built"
    rrel, map_stem = RETAIL[mod_stem]
    retail = os.path.join(DEPOT, rrel)
    mp, tag = find_map(map_stem)
    out_json = os.path.join(out_dir, mod_stem + ".json")
    cmd = [sys.executable, os.path.join(WIN_DIR, "winmatch.py"), retail, ours, "--json", out_json]
    if mp:
        cmd += ["--map", mp]
    else:
        # create an empty map so winmatch can still run found-matching
        emp = os.path.join(out_dir, "_empty.map")
        open(emp, "w").close()
        cmd += ["--map", emp]
    if tu:
        cmd.append("--tu")
    if labels:
        cmd.append("--labels")
    p = subprocess.run(cmd, capture_output=True, text=True)
    if p.returncode != 0:
        return mod_stem, None, "error: " + (p.stderr or p.stdout).strip()[:200]
    if tu or labels:
        print(p.stdout)
    d = json.load(open(out_json))
    return mod_stem, d["summary"], tag


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("modules", nargs="+")
    ap.add_argument("--out", default=DEFAULT_OUT)
    ap.add_argument("--tu", action="store_true")
    ap.add_argument("--labels", action="store_true")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    pct = lambda x, y: 100.0 * x / max(1, y)
    print("| module | map | our fns (B) | found (% B) | named | exact / strict (% B) | retail non-CRT covered (% B) |")
    print("|---|---|---|---|---|---|---|")
    for n in a.modules:
        mod_stem, s, tag = measure_one(n, a.out, tu=a.tu, labels=a.labels)
        if s is None:
            print("| %s | - | %s | | | | |" % (mod_stem, tag))
            continue
        g = lambda k: s.get(k, 0)
        print("| %s | %s | %d (%d B) | %d (%.1f%%) | %d | %d / %d (%.1f%%) | %d/%d (%.1f%%) |" % (
            mod_stem, tag, g("funcs"), g("bytes"), g("found"), pct(g("found_bytes"), g("bytes")),
            g("named"), g("exact"), g("strict"), pct(g("strict_bytes"), g("bytes")),
            g("retail_covered_funcs"), g("retail_own_funcs"), pct(g("retail_covered_bytes"), g("retail_own_bytes")),
        ), flush=True)


if __name__ == "__main__":
    main()
