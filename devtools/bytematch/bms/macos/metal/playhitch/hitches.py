#!/usr/bin/env python3
"""Summarise the hitch lines of a route.py run (or of any console log or terminal log with them).

usage: hitches.py <console.log> [--all]

Phases come from route.py's markers (RT_PLAY .. RT_PLAYEND: play; RT_MENU .. RT_MENUEND: pause menu); without
markers every line counts as play. For the main thread's [frame] lines the biggest part names the hitch:
  server / client / client dll / sound / input: game code on the main thread (the same on GL and Metal);
  render (own): the main thread's own render work (the game's view setup, culling, queueing draws);
  render-thread wait: the main thread waited for the render thread (the renderer or the GPU behind it);
  sleep: fps cap or unfocused sleep; other: what no segment covers (UI, window events, async file work).
For tometal's lines: waited (the render thread had no work: the main thread was late), work (the render thread
itself), and inside work the CPU waits (free frame = GPU behind, drawable, readbacks, query waits) and the GPU time.
"""
import collections
import re
import sys

path = sys.argv[1]
show_all = "--all" in sys.argv
lines = open(path, errors="replace").read().split("\n")
FR = re.compile(r"\[frame\] hitch ([\d.]+) ms \(main thread\): server ([\d.]+) \((\d+) ticks\), client ([\d.]+), client dll ([\d.]+), "
                r"render ([\d.]+) \(waiting for the render thread ([\d.]+)\), sound ([\d.]+), input ([\d.]+) \(commands ([\d.]+)\), "
                r"fps cap or unfocused sleep ([\d.]+), window events ([\d.]+) \(Mac drawable update ([\d.]+)\), frame start ([\d.]+), console flush ([\d.]+), other (-?[\d.]+); material system locks waited ([\d.]+) \((\d+)\); (?:file I/O ([\d.]+) \(\d+ opens [\d.]+, \d+ reads [\d.]+, \d+ KB\); )?"
                r"render thread's last frame ([\d.]+) busy, ([\d.]+) waiting for work")
MT = re.compile(r"\[tometal\] hitch ([\d.]+) ms: render thread worked ([\d.]+) ms after the last present, (?:\(not queued\) )?waited ([\d.]+) ms for the main thread's frame, ([\d.]+) ms on it "
                r"\(present ([\d.]+)\); waits: free frame ([\d.]+), drawable ([\d.]+), (\d+) readbacks ([\d.]+), (\d+) query or serial waits ([\d.]+), "
                r"UI snapshots ([\d.]+), (\d+) archive lookups ([\d.]+); GPU ([\d.]+) ms finished since the last present \(longest command buffer ([\d.]+)\); (\d+) pipeline builds ([\d.]+)")
has_markers = any("RT_PLAY" in l or "RT_IDLE" in l for l in lines)
phase = "load" if has_markers else "play"
frames, metal = [], []
for l in lines:
    if "RT_PLAYEND" in l:
        phase = "after"
    elif "RT_PLAY" in l and "echo" not in l:
        phase = "play"
    elif "RT_SPAM" in l and "echo" not in l:
        phase = "spam"
    elif "RT_IDLE" in l and "echo" not in l:
        phase = "idle"
    elif "RT_END" in l and "echo" not in l and phase in ("idle", "spam"):
        phase = "after"
    elif "RT_MENUEND" in l:
        phase = "after"
    elif "RT_MENU" in l and "echo" not in l:
        phase = "menu"
    m = FR.search(l)
    if m:
        v = [float(x) if x is not None else 0.0 for x in m.groups()]
        wall, server, ticks, client, cldll, render, rwait, sound, inp, cmds, sleep, pump, macdraw, fstart, cflush, other, lockw, locks, fio, rbusy, ridle = v
        parts = {"server": server, "client": client, "client dll": cldll, "render (own)": render - rwait,
                 "render-thread wait": rwait, "sound": sound, "input": inp, "sleep": sleep, "window events": pump - macdraw,
                 "Mac drawable update": macdraw, "frame start (client)": fstart, "console flush": cflush, "other": other}
        if cmds > 0.5 * wall:
            parts = {"test driver's exec": cmds}
        top = max(parts, key=parts.get)
        if fio >= 0.5 * wall:
            top = "file I/O on the main thread"
        frames.append(dict(phase=phase, ms=wall, top=top, parts=parts, line=l.strip(), ticks=int(ticks), lockw=lockw))
    m = MT.search(l)
    if m:
        v = [float(x) for x in m.groups()]
        ms, tail, idle, work, present, inflight, drawable, nrb, rb, nq, qw, ui, nlk, lk, gpu, gpumax, nb, buildms = v
        waits = {"free frame (GPU behind)": inflight, "drawable": drawable, "readbacks": rb, "query waits": qw, "UI snapshots": ui,
                 "pipeline builds": buildms, "archive lookups": lk}
        if gpu >= 0.8 * ms or gpumax >= 0.5 * ms:
            top = "GPU (command buffers busy most of the interval)"
        elif tail >= max(idle, work):
            top = "render thread: work after the last present"
        elif idle >= work:
            top = "waited for the main thread"
        else:
            w = max(waits, key=waits.get)
            top = f"render thread: {w}" if waits[w] > 0.5 * work else "render thread: own work"
        metal.append(dict(phase=phase, ms=ms, top=top, line=l.strip(), gpu=gpu, gpumax=gpumax))


def bucket(ms):
    return "50-100" if ms < 100 else "100-250" if ms < 250 else "250-1000" if ms < 1000 else ">1000"


for name, rows in (("main thread [frame]", frames), ("render thread [tometal]", metal)):
    print(f"== {name}: {len(rows)} hitch lines")
    for ph in ("load", "play", "idle", "spam", "menu", "after"):
        sel = [r for r in rows if r["phase"] == ph]
        if not sel:
            continue
        b = collections.Counter(bucket(r["ms"]) for r in sel)
        c = collections.Counter(r["top"] for r in sel)
        print(f"  {ph}: {len(sel)}  sizes {dict(b)}  worst {max(r['ms'] for r in sel):.1f} ms")
        for k, n in c.most_common():
            ms = [r["ms"] for r in sel if r["top"] == k]
            print(f"      {n:4d}  {k}  (median {sorted(ms)[len(ms) // 2]:.1f} ms, worst {max(ms):.1f})")
    print()
for r in frames + metal:
    if r["phase"] == "play" or show_all:
        print(f"[{r['phase']}] {r['line']}")
