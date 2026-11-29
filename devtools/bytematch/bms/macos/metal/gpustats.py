#!/usr/bin/env python3
"""GPU time per frame and ordering statistics from tometal's mtl_stats lines in parity captures.

usage: gpustats.py LABEL=cap1,cap2,... [LABEL=...]

For each scene, the median over the last N mtl_stats lines of its console.log (the frozen scene's timing
window), then the median over the set's runs: GPU ms per frame, fence waits, pass restarts for waits and
pass restarts to sample a copy of a target, per frame.
"""
import argparse
import re
import statistics
from pathlib import Path

PAT = re.compile(r"(?P<fps>[\d.]+) fps: .*?(?P<passes>[\d.]+) passes.*?(?P<waits>[\d.]+) fence waits per frame"
                 r"(?: \((?P<mid>[\d.]+) in mid-pass, (?P<restarts>[\d.]+) pass restarts\))?"
                 r"(?:; (?P<copies>[\d.]+) restarts to sample a copy of a target)?; GPU (?P<gpu>[\d.]+) ms per frame")


def scene_stats(console: Path, last: int):
    rows = [m.groupdict() for m in map(PAT.search, console.read_text(errors="replace").splitlines()) if m]
    rows = rows[-last:]
    if not rows:
        return None
    med = lambda k: statistics.median(float(r[k] or 0) for r in rows)
    return {k: med(k) for k in ("gpu", "waits", "restarts", "copies", "passes", "fps")}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("sets", nargs="+")
    ap.add_argument("--last", type=int, default=5)
    a = ap.parse_args()
    data, order = {}, []
    for spec in a.sets:
        label, paths = spec.split("=", 1)
        per = {}
        for p in paths.split(","):
            for console in sorted(Path(p).glob("*/console.log")):
                s = scene_stats(console, a.last)
                if s:
                    per.setdefault(console.parent.name, []).append(s)
                    if console.parent.name not in order:
                        order.append(console.parent.name)
        data[label] = {k: {f: statistics.median(x[f] for x in v) for f in v[0]} for k, v in per.items()}
    labels = list(data)
    print("| scene | " + " | ".join(f"{l} GPU ms" for l in labels) + " | " + " | ".join(f"{l} waits / restarts / copies" for l in labels) + " |")
    print("|---|" + "---:|" * len(labels) + "---|" * len(labels))
    for s in order:
        g = [f"{data[l][s]['gpu']:.2f}" if s in data[l] else "-" for l in labels]
        w = [f"{data[l][s]['waits']:.0f} / {data[l][s]['restarts']:.1f} / {data[l][s]['copies']:.1f}" if s in data[l] else "-" for l in labels]
        print(f"| {s} | " + " | ".join(g) + " | " + " | ".join(w) + " |")


if __name__ == "__main__":
    main()
