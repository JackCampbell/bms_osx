#!/usr/bin/env python3
"""Compare route.py runs' play phases (lane bms-r12-playhitch): main-thread hitch frames, their window-event time
(the Qt UI's console among it), tometal's lines in the game console, render-thread hitches.

usage: abstats.py <run-dir>...
Frames that are the test driver's own (its cfg exec, or its 0 KB read of that file on the busy USB disk) are left out.
"""
import re
import sys

FR = re.compile(r"\[frame\] hitch ([\d.]+) ms .*\(commands ([\d.]+)\).*window events ([\d.]+) \(Mac drawable update [\d.]+\).*file I/O ([\d.]+) \(\d+ opens [\d.]+, \d+ reads [\d.]+, (\d+) KB\)")
for d in sys.argv[1:]:
    lines = open(d + "/console.log", errors="replace").read().split("\n")
    play = False
    n = big = drv = 0
    total = win = 0.0
    tm_lines = mt = 0
    for l in lines:
        if "RT_PLAYEND" in l:
            play = False
        elif "RT_PLAY" in l and "echo" not in l:
            play = True
        if not play:
            continue
        m = FR.search(l)
        if m:
            ms, cmds, w, fio, kb = float(m.group(1)), float(m.group(2)), float(m.group(3)), float(m.group(4)), int(m.group(5))
            # The test driver's own frames: its control cfg exec (commands) or its read of that tiny file (0 KB).
            if cmds >= 0.5 * ms or ( kb == 0 and fio >= 0.5 * ms ):
                drv += 1
                continue
            n += 1
            big += ms >= 100
            total += ms
            win += w
        elif "[tometal] hitch" in l:
            mt += 1
        elif "[tometal]" in l:
            tm_lines += 1
    run = open(d + "/run.txt").read().split("\n")
    load = [r for r in run if r.startswith("load at start")]
    print(f"{d.split('/')[-1]:8s} driver frames {drv:3d}; main-thread hitches {n:4d} (>=100 ms {big:3d}), {total / 1000:6.1f} s in them, window events "
          f"{win / 1000:5.2f} s; render-thread hitches {mt:4d}; other tometal lines in the console {tm_lines:4d}; {load[0][:60] if load else ''}")
