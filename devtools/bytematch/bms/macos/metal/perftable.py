#!/usr/bin/env python3
"""GL against Metal frame times from parity captures (capture.py stats.json), as a Markdown table.

usage: perftable.py --gl <capture> [--gl <capture> ...] --metal <capture> [--metal <capture> ...]

With several captures per renderer, each scene shows the median over runs of the per-run median and p99, so a
run that met a load spike from another process does not decide the row. Load is the 1-minute load average at
the start of each scene, averaged over that renderer's runs.
"""
import argparse
import json
import statistics
from pathlib import Path


def load(paths):
    runs = [json.loads((Path(p) / "stats.json").read_text())["scenes"] for p in paths]
    out = {}
    for run in runs:
        for name, s in run.items():
            ft = s.get("frametimes") or {}
            if s.get("status") != "ok" or "median_ms" not in ft:
                continue
            out.setdefault(name, []).append((ft["median_ms"], ft["p99_ms"], (s.get("load_avg_start") or [0])[0]))
    return {k: (statistics.median(x[0] for x in v), statistics.median(x[1] for x in v),
                statistics.mean(x[2] for x in v), len(v)) for k, v in out.items()}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gl", action="append", required=True)
    ap.add_argument("--metal", action="append", required=True)
    a = ap.parse_args()
    gl, mtl = load(a.gl), load(a.metal)
    order = list(json.loads((Path(a.gl[0]) / "stats.json").read_text())["scenes"])
    print("| scene | GL median ms | Metal median ms | Metal/GL | GL p99 ms | Metal p99 ms | load GL / Metal |")
    print("|---|---:|---:|---:|---:|---:|---|")
    for name in order:
        if name not in gl or name not in mtl:
            continue
        g, m = gl[name], mtl[name]
        print(f"| {name} | {g[0]:.2f} | {m[0]:.2f} | {m[0] / g[0]:.2f} | {g[1]:.2f} | {m[1]:.2f} | {g[2]:.1f} / {m[2]:.1f} |")


if __name__ == "__main__":
    main()
