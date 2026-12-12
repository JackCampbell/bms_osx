#!/usr/bin/env python3
"""analyze.py <run dir>...: per cold map run (stutterwalk STUT_MAP output) of lane bms-metal-required.

- in-frame pipeline time: the session lines (before: "draws not skipped ... ms in all"; after: "draws built for in the
  frame ... ms in all" plus "budgeted waits ... ms");
- frames over 100 ms after the map's first frame that held pipeline work in the frame (hitch lines with "N pipeline
  builds" N > 0, or budgeted waits), worst one; all frames over 100 ms after the map's first frame;
- skipped-draw frames (GL_SKIPPED) after the map's first frame and in the walk, draws;
- per off-screen target with skipped draws (GL_SKIPTARGETS, after only): frames with skips, the longest run of
  consecutive rendered frames with skips, and its length in ms (how soon the view came back).
"""
import re
import sys
from pathlib import Path


def runs(path):
    d = Path(path)
    out = (d / "stdout.log").read_text(errors="replace").splitlines()
    con = (d / "console.log").read_text(errors="replace")
    stats = (d / "stats.txt").read_text(errors="replace")
    presents = [float(l.split()[1]) for l in out if l.startswith("GL_PRESENT ")]
    # The map's first frame: the first present after the loading screen's last long gap that the stats call the load.
    # stutterstats marks phases; use the walk start and the first frame after the longest gap before it.
    walk = re.search(r"^walk1\s+([\d.]+)\s+(\d+)", stats, re.M)
    gaps = []
    for i in range(1, len(presents)):
        gaps.append((presents[i] - presents[i - 1], presents[i]))
    # map start: end of the longest gap (the level load) in the session
    longest = max(gaps) if gaps else (0, presents[0] if presents else 0)
    t_map = longest[1]
    # hitch lines with their frame length, in order; the stats gaps list each with its tometal lines
    blocks = re.findall(r"^  (\w+)\s+t=\s*([\d.]+)s \+\s*[\d.]+s\s+([\d.]+) ms.*?\n((?:      .*\n)*)", stats, re.M)
    t0 = presents[0] if presents else 0
    play_slow, play_build = [], []
    load_build = []
    # the level load: the longest gap stutterstats lists; the blocks after it are play
    k_load = max(range(len(blocks)), key=lambda k: float(blocks[k][2])) if blocks else -1
    for k, (phase, t, gap, lines) in enumerate(blocks):
        m = re.search(r"hitch [\d.]+ ms: (\d+) pipeline builds ([\d.]+) ms.*?(?:(\d+) budgeted pipeline waits ([\d.]+) ms)?,", lines)
        held = m and (int(m.group(1)) > 0 or (m.group(3) and float(m.group(4)) > 0))
        rec = (float(gap), int(m.group(1)), float(m.group(2)), float(m.group(4) or 0),
               "%s %+.1fs" % (phase, float(t) - float(blocks[k_load][1]))) if m else None
        if k < k_load:
            continue
        if k == k_load:
            if held:
                load_build.append(rec)	# the frame that ends the level load (the map's first frame)
            continue
        play_slow.append(float(gap))
        if held:
            play_build.append(rec)
    skipped = [(float(l.split()[1]), int(l.split()[2])) for l in out if l.startswith("GL_SKIPPED ")]
    after_map = [s for s in skipped if s[0] > t_map]
    # per target
    frame_idx = {t: i for i, t in enumerate(presents)}
    targets = {}
    for l in out:
        if not l.startswith("GL_SKIPTARGETS "):
            continue
        parts = l.split()
        t = float(parts[1])
        if t <= t_map:
            continue
        # the present that follows (GL_SKIPPED/GL_SKIPTARGETS are printed right after GL_PRESENT of that frame)
        i = next((k for k in range(len(presents) - 1, -1, -1) if presents[k] <= t), 0)
        for item in parts[2:]:
            name, why, n = item.rsplit(":", 2)
            if name == "backbuffer" and why == "none":
                continue
            targets.setdefault((name, why), []).append((i, int(n)))
    sess = [l.split("[tometal] ", 1)[1] for l in con.splitlines() if "[tometal] session:" in l]
    return dict(load_build=load_build, t_map=t_map - t0, play_slow=play_slow, play_build=play_build, after_map=after_map, targets=targets,
                sess=sess, presents=presents, walk=walk.groups() if walk else None)


def main():
    for p in sys.argv[1:]:
        r = runs(p)
        print(f"## {Path(p).name}  (map's first frame {r['t_map']:.1f} s after the first frame)")
        for s in r["sess"][-3:]:
            if "draws" in s and ("in the frame" in s or "not skipped" in s or "budgeted" in s):
                print("   " + s[:330])
        pb = r["play_build"]
        print(f"   frames >100 ms after map start: {len(r['play_slow'])} (worst {max(r['play_slow'], default=0):.0f} ms); "
              f"holding in-frame pipeline work: {len(pb)}" + (f", worst {max(pb)[0]:.0f} ms" if pb else ""))
        for g in r["load_build"]:
            print(f"   map's first frame (ends the load gap of {g[0]:.0f} ms): {g[1]} builds {g[2]:.1f} ms, budgeted waits {g[3]:.1f} ms")
        for g in sorted(pb, reverse=True)[:6]:
            print(f"      {g[4]} {g[0]:.0f} ms: {g[1]} builds {g[2]:.1f} ms, budgeted waits {g[3]:.1f} ms")
        am = r["after_map"]
        print(f"   skipped-draw frames after map start: {len(am)} ({sum(n for _, n in am)} draws); walk phase (secs, frames): {r['walk']}")
        if r["targets"]:
            print("   off-screen targets with skipped draws (frames, longest run of consecutive frames, ms):")
            pres = r["presents"]
            for (name, why), fr in sorted(r["targets"].items(), key=lambda kv: -len(kv[1]))[:12]:
                idx = sorted(set(i for i, _ in fr))
                best, run, start, bstart = 1, 1, idx[0], idx[0]
                for a, b in zip(idx, idx[1:]):
                    if b == a + 1:
                        run += 1
                    else:
                        run, start = 1, b
                    if run > best:
                        best, bstart = run, start
                ms = (pres[min(bstart + best, len(pres) - 1)] - pres[bstart]) * 1000
                print(f"      {name} ({why}): {len(idx)} frames, {sum(n for _, n in fr)} draws, longest {best} frames / {ms:.0f} ms")


main()
