#!/usr/bin/env python3
"""runstats.py <run dir>...: one line per stutterwalk run (lane bms-r12-prebuild).

load       1-minute load average at the start (walk.txt)
loaded s   seconds from launch to the save loaded (driver.out; includes start-up and the menu wait)
pre-build  the recipe lists' pre-build: pipelines (compiled) and ms
bg all     pipelines built for a draw in the background, the whole session ("in all" of the last stats line)
bg play    "pipeline (background)" lines (builds over 20 ms) after the save loaded
skipped    draws skipped waiting for a pipeline (session)
scene      scene draws that waited within mtl_wait_scene_ms (ready in the wait / left out)
waits ms   budgeted waits in all
sib q/b/c  siblings queued / built / compiled; used = siblings a draw then used
sib s      seconds from the first sibling queued to the last batch built (engine clock of GL_PRESENT lines)
walk       the walk phase (stats.txt): frames over 50 / over 100 ms, worst ms, frames with draws left out / draws left out
dev MB     Metal device allocations at the end (mtl_mem)
"""
import re
import sys
from pathlib import Path


def one(d):
    d = Path(d)
    t = (d / "stdout.log").read_text(errors="replace")
    w = (d / "walk.txt").read_text() if (d / "walk.txt").exists() else ""
    drv = (d / "driver.out").read_text(errors="replace") if (d / "driver.out").exists() else ""
    r = {"run": d.name}
    m = re.search(r"load \{ ([\d.]+)", w)
    r["load"] = m.group(1) if m else "?"
    m = re.search(r"([\d.]+)s \S+ loaded: True", drv)
    r["loaded"] = m.group(1) if m else "-"
    pb = re.findall(r"pre-built (\d+) pipelines .*?; (\d+) compiled, \d+ from the shipped archive\) in (\d+) ms", t)
    r["prebuild"] = f"{pb[-1][0]} ({pb[-1][1]}) {pb[-1][2]}" if pb else "?"
    st = re.findall(r"pipelines: \d+ sent to a background build, \d+ draws skipped waiting for one \((\d+) and (\d+) in all\)", t)
    r["bg_all"], r["skipped"] = (st[-1][0], st[-1][1]) if st else ("?", "?")
    i = t.find("STUT_MAPLOADED")
    play = t[i:] if i >= 0 else ""
    bg = [float(x) for x in re.findall(r"pipeline \(background\) .*?, ([\d.]+) ms until ready", play)]
    r["bg_play"] = f"{len(bg)}" + (f" (med {sorted(bg)[len(bg)//2]:.0f}, max {max(bg):.0f})" if bg else "")
    s = re.findall(r"session: budgeted waits ([\d.]+) ms in all; pipeline ready in the wait: query \d+, depth \d+, off-screen target \d+, scene (\d+); "
                   r"left out after it: query \d+, depth \d+, off-screen target \d+, scene (\d+)", t)
    r["scene"] = f"{s[-1][1]}/{s[-1][2]}" if s else "?"
    r["waits"] = s[-1][0] if s else "?"
    sib = re.findall(r"pipeline siblings this session: (\d+) queued, (\d+) built \((\d+) compiled\), (\d+) not buildable ahead, (\d+) failed, (\d+) used by draws", t)
    r["sib"] = f"{sib[-1][0]}/{sib[-1][1]}/{sib[-1][2]} used {sib[-1][5]}" if sib else "-"
    mem = re.findall(r"Metal device allocations ([\d.]+) MB", t)
    r["dev"] = mem[-1] if mem else "?"
    clock, first, last = 0.0, None, None
    for line in t.splitlines():
        m = re.match(r"GL_PRESENT ([\d.]+)", line)
        if m:
            clock = float(m.group(1))
        elif "pipeline siblings:" in line and " queued" in line and first is None:
            first = clock
        elif "pipeline siblings:" in line and " built " in line:
            last = clock
    r["sib_s"] = f"{last - first:.0f}" if first is not None and last is not None else "-"
    st = (d / "stats.txt").read_text() if (d / "stats.txt").exists() else ""
    m = re.search(r"^walk1\s+[\d.]+\s+\d+\s+[\d.]+\s+([\d.]+)\s+(\d+)\s+(\d+)\s+[\d.]+\s+(\d+)\s+(\d+)", st, re.M)
    r["walk"] = f"{m.group(3)}/{m.group(2)} {float(m.group(1)):.0f} {m.group(4)}/{m.group(5)}" if m else "-"
    h = [float(x) for x in re.findall(r"\[tometal\] hitch ([\d.]+) ms", play)]
    r["hitch"] = f"{len(h)}/{sum(1 for x in h if x >= 100)}"
    return r


cols = [("run", 26), ("load", 5), ("loaded", 7), ("prebuild", 20), ("bg_all", 6), ("bg_play", 20), ("skipped", 7),
        ("scene", 8), ("waits", 8), ("hitch", 8), ("sib", 26), ("sib_s", 5), ("walk", 16), ("dev", 7)]
print(" ".join(f"{c:>{w}}" for c, w in cols))
for d in sys.argv[1:]:
    try:
        r = one(d)
    except FileNotFoundError as e:
        print(d, "missing", e)
        continue
    print(" ".join(f"{str(r[c]):>{w}}" for c, w in cols))
