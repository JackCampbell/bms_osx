#!/usr/bin/env python3
"""Print the owning lane branch of each path (COMMON.md ownership, integration 3).

usage: owner.py PATH...        (or paths on stdin)
       owner.py --conflicts    (owner of every unmerged path in the index)
"""
import os
import re
import subprocess
import sys

BRIEFS = "/Volumes/Storage/sco/bms-survey/briefs"
CROWBAR = {
    "bms-cb-ai-r3": "crowbar-server-ai.txt",
    "bms-cb-npc1-r2": "crowbar-server-npc1.txt",
    "bms-cb-npc2-r2": "crowbar-server-npc2.txt",
    "bms-cb-weapons-r3": "crowbar-server-weapons.txt",
    "bms-cb-world-r2": "crowbar-server-world.txt",
    "bms-ccl-hud": "crowbar-client-hud.txt",
    "bms-ccl-npc-weapons": "crowbar-client-npc-weapons.txt",
    "bms-ccl-world-a-r2": "crowbar-client-world-a.txt",
    "bms-ccl-world-b": "crowbar-client-world-b.txt",
}
# Split lanes: files released by the original lane, listed in its SPLIT.md.
SPLITS = {
    "bms-cb-weapons2": "bms-cb-weapons-r3:devtools/bytematch/bms/cb-weapons/SPLIT.md",
    "bms-cb-npc3": "bms-cb-npc2-r2:devtools/bytematch/bms/cb-npc2/SPLIT.md",
}
LANE_DIRS = {
    "tier": "bms-tier-r3", "engine": "bms-engine-r3", "headers": "bms-headers-r2",
    "server": "bms-server-r2", "small": "bms-small-r2", "libs": "bms-small-r2",
    "dedicated": "bms-small-r2", "vphysics": "bms-small-r2", "render": "bms-render-r2",
    "matsys": "bms-render-r2", "ui": "bms-ui-r2", "client": "bms-client-r2",
    "symbols": "bms-symbols", "integration": "bms-int-3", "cb-ai": "bms-cb-ai-r3",
    "cb-weapons": "bms-cb-weapons-r3", "cb-weapons2": "bms-cb-weapons2",
    "cb-npc1": "bms-cb-npc1-r2", "cb-npc2": "bms-cb-npc2-r2", "cb-npc3": "bms-cb-npc3",
    "cb-world": "bms-cb-world-r2", "ccl-world-a": "bms-ccl-world-a-r2",
}
# bms-ccl-shared owns the CLIENT_DLL parts of these (server lanes keep the rest).
CCL_SHARED = re.compile(r"^game/shared/bms/[^/]+\.cpp$|^game/client/bms/c_bms_player\.cpp$")
PREFIXES = [
    ("public/togl/", "bms-render-r2"),
    ("materialsystem/shaderapiempty/", "bms-small-r2"),
] + [(p + "/", "bms-tier-r3") for p in (
    "tier0", "tier1", "mathlib", "vstdlib", "public/tier0", "public/tier1", "public/mathlib",
    "public/vstdlib", "utils/lzma", "tier2", "tier3", "appframework", "dmxloader")] + [
    ("public/", "bms-headers-r2"),
    ("common/", "bms-headers-r2"),
    ("engine/", "bms-engine-r3"),
] + [(p + "/", "bms-small-r2") for p in (
    "datacache", "studiorender", "soundemittersystem", "scenefilecache", "replay", "dedicated",
    "dedicated_main", "launcher", "launcher_main", "filesystem", "vphysics", "ivp")] + [
    ("materialsystem/", "bms-render-r2"),
    ("togl/", "bms-render-r2"),
] + [(p + "/", "bms-ui-r2") for p in (
    "vgui2", "vguimatsurface", "gameui", "serverbrowser", "inputsystem", "blackmesaui", "gameui2")] + [
    ("game/server/", "bms-server-r2"),
    ("game/shared/", "bms-server-r2"),
    ("game/client/", "bms-client-r2"),
    ("devtools/", "bms-build (coordinator)"),
]


def load_crowbar():
    files, stems = {}, {}
    for lane, name in CROWBAR.items():
        for line in open(os.path.join(BRIEFS, name)):
            line = line.split("#")[0].strip()
            if not line:
                continue
            paths = [line.split()[0]]
            # client lists: "path<TAB># link N, stub <stubpath>, ..."
            for p in paths:
                files[p] = lane
                stems[os.path.splitext(p)[0]] = lane
        if name.startswith("crowbar-client"):
            for line in open(os.path.join(BRIEFS, name)):
                if ", stub " in line:
                    stub = line.split(", stub ")[1].split(",")[0].strip()
                    if stub != "None":
                        files[stub] = lane
                        stems[os.path.splitext(stub)[0]] = lane
    for lane, spec in SPLITS.items():
        text = subprocess.run(["git", "show", spec], capture_output=True, text=True).stdout
        released = text.split("## Kept")[0]
        for p in re.findall(r"game/(?:server|shared|client)/[\w/]+\.(?:cpp|h)", released):
            files[p] = lane
            stems[os.path.splitext(p)[0]] = lane
    return files, stems


FILES, STEMS = load_crowbar()


def owner(path):
    note = " (+ bms-ccl-shared for CLIENT_DLL parts)" if CCL_SHARED.match(path) else ""
    if path in FILES:
        return FILES[path] + note
    stem = os.path.splitext(path)[0]
    if stem in STEMS:
        return STEMS[stem] + " (by stem)" + note
    parts = path.split("/")
    if path.startswith("devtools/bytematch/bms/") and len(parts) > 4:
        d = parts[3]
        if d in LANE_DIRS:
            return LANE_DIRS[d]
        if d.startswith(("cb-", "ccl-")):
            return "bms-" + d
        if d == "requests":
            return "requesting lane (" + parts[4].split("-")[0] + ")"
    for prefix, lane in PREFIXES:
        if path.startswith(prefix):
            return lane + note
    return "unowned"


def main():
    args = sys.argv[1:]
    if args == ["--conflicts"]:
        out = subprocess.run(["git", "diff", "--name-only", "--diff-filter=U"],
                             capture_output=True, text=True, check=True).stdout
        args = out.split()
    elif not args:
        args = sys.stdin.read().split()
    for p in args:
        print(f"{owner(p)}\t{p}")


if __name__ == "__main__":
    main()
