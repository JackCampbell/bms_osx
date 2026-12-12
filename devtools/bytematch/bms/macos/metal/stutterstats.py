#!/usr/bin/env python3
"""Hitches in frames shown, per phase, of a stutterwalk.py run (or any -gl_trace_frames log with STUT_ markers).

usage: stutterstats.py <stdout.log> [--list MS] [--json] [--present]

Frames shown: under Metal the GL_SHOWN lines (one per drawable the present path handed to the display), under
GL every GL_PRESENT (every swap reaches the window server). A hitch is the gap between two frames shown. Each
gap belongs to the phase its later frame is in:
  start       launch .. STUT_WALK1: the menu (a menu-only run), or the save's load from the command line
              and the first seconds in the map
  load        STUT_LOAD .. STUT_WALK1 (a load from the menu)
  walk1       bm_c2a1a, STUT_WALK1 .. STUT_TRANSITION
  transition  STUT_TRANSITION .. STUT_WALK2 (the bm_c2a1b load)
  walk2       STUT_WALK2 .. STUT_END
Per phase: frames, worst gap, gaps over 100 ms and 50 ms, "smooth after": seconds from the phase start to
the end of its last gap over 100 ms (0 when none), and pop-in: frames that left out draws for want of a
pipeline, and those draws (GL_SKIPPED lines, Metal builds from lane bms-metal-firstload on). Every gap over --list ms (default 100) is listed with the
time since the first frame and since its phase start, and the tometal hitch line logged with it, if any.
"""
import json
import sys

FORCE_PRESENT = "--present" in sys.argv		# count Present calls even when GL_SHOWN lines exist

PHASES = [("STUT_LOAD", "load"), ("STUT_WALK1", "walk1"), ("STUT_TRANSITION", "transition"),
          ("STUT_WALK2", "walk2"), ("STUT_END", "end")]


def parse(path):
    lines = open(path, errors="replace").read().splitlines()
    shown_key = "GL_SHOWN " if any(l.startswith("GL_SHOWN ") for l in lines) and not FORCE_PRESENT else "GL_PRESENT "
    phase, frames, starts, pending_hitch = "start", [], {}, []
    skipped = {}	# per phase: [frames that left out draws for want of a pipeline (GL_SKIPPED), draws]
    marks = dict(PHASES)
    for l in lines:
        if l.startswith("GL_SKIPPED "):
            d = skipped.setdefault(phase, [0, 0])
            d[0] += 1
            d[1] += int(l.split()[2])
            continue
        if l.startswith(shown_key):
            t = float(l.split()[1])
            frames.append((t, phase, list(pending_hitch)))
            pending_hitch.clear()
            if phase not in starts:
                starts[phase] = t
            continue
        if "[tometal] hitch" in l or "[tometal] pipeline " in l:
            pending_hitch.append(l.strip()[:220])
            continue
        s = l.strip()
        for mk, name in PHASES:
            if mk in s.split() and not s.startswith("alias") and "echo" not in s:
                phase = name
                starts.setdefault(name + "_mark", frames[-1][0] if frames else 0.0)
    starts["_skipped"] = skipped
    return shown_key.strip(), frames, starts


def main():
    args = sys.argv[1:]
    list_ms = 100.0
    if "--list" in args:
        list_ms = float(args[args.index("--list") + 1])
    as_json = "--json" in args
    path = [a for i, a in enumerate(args) if not a.startswith("--") and (i == 0 or args[i - 1] != "--list")][0]
    key, frames, starts = parse(path)
    if len(frames) < 2:
        print(f"{path}: fewer than 2 frames shown")
        return
    t_first = frames[0][0]
    per = {}
    listed = []
    for (ta, _, _), (tb, ph, hl) in zip(frames, frames[1:]):
        gap = (tb - ta) * 1000.0
        d = per.setdefault(ph, {"frames": 0, "worst": 0.0, "over100": 0, "over50": 0, "smooth_after": 0.0,
                                "start": starts.get(ph + "_mark", ta), "end": tb})
        d["frames"] += 1
        d["worst"] = max(d["worst"], gap)
        d["end"] = tb
        if gap > 50:
            d["over50"] += 1
        if gap > 100:
            d["over100"] += 1
            d["smooth_after"] = max(d["smooth_after"], tb - d["start"])
        if gap > list_ms:
            listed.append((ph, tb - t_first, tb - d["start"], gap, hl, tb))
    if as_json:
        print(json.dumps({"key": key, "phases": per, "hitches": listed}, indent=1))
        return
    print(f"{path}: frames shown counted from {key} ({len(frames)} frames, {frames[-1][0] - t_first:.0f} s)")
    skipped = starts.get("_skipped", {})
    print(f"{'phase':<11} {'secs':>6} {'frames':>7} {'fps':>6} {'worst ms':>9} {'>100':>5} {'>50':>5} {'smooth after s':>15} "
          f"{'pop-in frames':>13} {'draws':>6}")
    order = ["start", "load", "walk1", "transition", "walk2", "end"]
    for ph in order:
        if ph not in per:
            continue
        d = per[ph]
        secs = d["end"] - d["start"]
        print(f"{ph:<11} {secs:6.1f} {d['frames']:7d} {d['frames'] / secs if secs > 0 else 0:6.1f} {d['worst']:9.1f} "
              f"{d['over100']:5d} {d['over50']:5d} {d['smooth_after']:15.1f} {skipped.get(ph, [0, 0])[0]:13d} {skipped.get(ph, [0, 0])[1]:6d}")
    print(f"gaps over {list_ms:.0f} ms (phase, s since first frame, s into phase, gap ms, engine clock = s since launch at "
          f"its end; tometal lines logged with it):")
    for ph, t, tp, gap, hl, tabs in listed:
        print(f"  {ph:<10} t={t:7.2f}s +{tp:6.2f}s {gap:8.1f} ms  (engine clock {tabs:.1f})")
        for h in hl[-3:]:
            print(f"      {h}")


if __name__ == "__main__":
    main()
