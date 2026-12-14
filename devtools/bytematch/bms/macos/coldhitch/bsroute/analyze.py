#!/usr/bin/env python3
"""analyze.py <run dir> [--list MS]: play-frame spikes per map of a r17 run (frametimes.txt + console.log)."""
import re, sys, time, collections
from pathlib import Path
d = Path(sys.argv[1]); LIST = float(sys.argv[sys.argv.index("--list") + 1]) if "--list" in sys.argv else 1e9
STAMP = re.compile(r"^(\d\d)/(\d\d)/(\d{4}) - (\d\d):(\d\d):(\d\d): (.*)$")
ev = []
if (d / "console.log").exists():
    for line in (d / "console.log").read_text(errors="replace").splitlines():
        m = STAMP.match(line)
        if not m: continue
        mo, da, y, H, M, S, text = m.groups()
        t = time.mktime((int(y), int(mo), int(da), int(H), int(M), int(S), 0, 0, -1))
        ev.append((t, text))
else:	# stdout.log from the pipe: "<arrival unix time> <line>"
    for line in (d / "stdout.log").read_text(errors="replace").splitlines():
        a, _, text = line.partition(" ")
        try: ev.append((float(a), text))
        except ValueError: pass
marks = [(t, x.split()[0][len("R17_MAP_"):]) for t, x in ev if x.startswith("R17_MAP_") and not x.startswith("R17_MAP_AGAIN")]
plays = [t for t, x in ev if x.startswith("Redownloading all lightmaps")]
shuts = [t for t, x in ev if "LevelShutdownPostEntity" in x]
end = next((t for t, x in ev if x.startswith("R17_END")), None)
tok = (d / "frametimes.txt").read_text().split()
off = float(tok[1]); frames = [(float(a) + off, float(b)) for a, b in (p.split(":") for p in tok[2:])]
windows = []
for tm, name in marks:
    tp = next((p for p in plays if p >= tm), None)
    if tp is None: continue
    te = next((x for x in shuts if x > tp), end or 1e18) - 1
    if end: te = min(te, end)
    windows.append(("map " + name, tp + 2, te))
hitch = [(t, x) for t, x in ev if x.startswith("[tometal] hitch") or x.startswith("[frame] hitch")]
def num(pat, s, default=0.0):
    m = re.search(pat, s); return float(m.group(1)) if m else default
tot = collections.Counter(); allf = []
for name, a, b in windows:
    fr = [ms for t, ms in frames if a <= t - ms / 1000 and t <= b]
    allf += fr
    if not fr: print(name, "no frames"); continue
    s = sorted(fr)
    print(f"{name}: {len(fr)} frames, {b-a:.0f} s, mean {sum(fr)/len(fr):.1f} ms, p99 {s[int(len(s)*0.99)]:.1f}, worst {s[-1]:.0f}; "
          f">50 ms {sum(x>50 for x in fr)}, >100 {sum(x>100 for x in fr)}, >250 {sum(x>250 for x in fr)}, >500 {sum(x>500 for x in fr)}; "
          f"time in >50 ms frames {sum(x for x in fr if x>50)/1000:.1f} s")
    for t, x in hitch:
        if a <= t <= b and x.startswith("[tometal] hitch"):
            tot["n"] += 1
            tot["frame"] += num(r"hitch ([\d.]+) ms", x)
            tot["pipeline builds"] += num(r"pipeline builds ([\d.]+) ms", x)
            tot["shader compile waits"] += num(r"shader compile waits ([\d.]+) ms", x)
            tot["pipeline waits"] += num(r"(?:budgeted )?pipeline waits ([\d.]+) ms", x)
            tot["shaders created"] += num(r"shaders created ([\d.]+) ms", x)
            tot["translations"] += num(r"translations ([\d.]+) ms", x)
            tot["archive lookups"] += num(r"archive lookups ([\d.]+)", x)
            tot["waited for main"] += num(r"waited ([\d.]+) ms for the main", x)
            tot["on it"] += num(r"main thread's frame, ([\d.]+) ms on it", x)
            tot["GPU"] += num(r"GPU ([\d.]+) ms finished", x)
            tot["readbacks"] += num(r"readbacks ([\d.]+)", x)
            tot["drawable"] += num(r"drawable ([\d.]+)", x)
            tot["free frame"] += num(r"free frame ([\d.]+)", x)
            if num(r"hitch ([\d.]+) ms", x) >= LIST: print("  ", time.strftime("%H:%M:%S", time.localtime(t)), x[:600])
        elif a <= t <= b and x.startswith("[frame] hitch"):
            tot["main n"] += 1
            for k, pat in (("main server", r"server ([\d.]+)"), ("main client", r"client ([\d.]+)"), ("main client dll", r"client dll ([\d.]+)"),
                           ("main render", r"render ([\d.]+)"), ("main wait render", r"waiting for the render thread ([\d.]+)"),
                           ("main file io", r"file I/O ([\d.]+)"), ("main other", r"other ([\d.]+)"), ("main sound", r"sound ([\d.]+)")):
                tot[k] += num(pat, x)
            if num(r"hitch ([\d.]+) ms", x) >= LIST: print("  ", time.strftime("%H:%M:%S", time.localtime(t)), x[:500])
s = sorted(allf)
if s:
    print(f"ALL: {len(s)} frames, >50 ms {sum(x>50 for x in s)}, >100 {sum(x>100 for x in s)}, >250 {sum(x>250 for x in s)}, worst {s[-1]:.0f}, top5 {[round(x) for x in s[-5:]]}")
print("hitch-line sums (ms):", {k: round(v, 1) for k, v in tot.items()})
